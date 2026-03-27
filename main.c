/******************************************************************************
 * File Name: main.c
 *
 * Version: 1.0
 *
 * Description:
 * Example of the PACSS ADC measuring current, voltage and temperature
 * and transferring the results to the host via isoUART.
 *
 * The current and voltage are continuously sampling at 7.8 ksps.
 * The temperature is periodically sampled at 15 Hz.
 *
 ******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

/******************************************************************************
 * Header Files
 *****************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/******************************************************************************
 * Macros
 *****************************************************************************/
/* VREFH is HPBGR = 1.2 [V] */
#define VREFH_VOLTAGE (1.2F)

/* VTS_REF is (VTS_SUP - VTS_RET)/3 = VDDA/3 = 1.1 [V], divided in PACSS RefSys */
#define VTS_REF_VOLTAGE (1.1F)

/* Shunt resistance on the evaluation kit is 4.02 [Ohm] */
#define SHUNT_RESISTANCE (4.02F)

/* Used for converting attenuated voltage back to voltage between pins.
 * Calculated with the condition in potentiometer is on its highest resistor
 * value point and the highest value is 250 [kohm] for the evaluation kit.
 * VSENSE inputs potential between 910 [kohm] resistor and potentiometer.
 * (910 + 250) / 250 = 4.64
 */
#define HVDIV_ATTENUATION_MV (4.64F)

/* Millivolts to volts */
#define MV_TO_V (1000U)

/* 25 degrees Celsius as room temperature represented in 12.20 fixed point */
#define ROOM_TEMPERATURE (0x01900000)

#define INITIAL_WDOG_COUNT (0x7F)

/* PACSS convert mode */
typedef enum
{
    CURRENT_MEASUREMENT,
    VOLTAGE_MEASUREMENT,
    EX_TEMP_MEASUREMENT,
} cy_en_dsadc_convert_mode_t;

/* Matches the PCVM_i base address of TLE9018 */
#define MULTI_READ_A_REG_ADDR_CURRENT_RESULT_LSB (ISOUART_NODE_config.baseAddressA)
#define MULTI_READ_A_REG_ADDR_CURRENT_RESULT_MSB (MULTI_READ_A_REG_ADDR_CURRENT_RESULT_LSB + 1)
#define MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_LSB (MULTI_READ_A_REG_ADDR_CURRENT_RESULT_MSB + 1)
#define MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_MSB (MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_LSB + 1)
#define MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_LSB (MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_MSB + 1)
#define MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_MSB (MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_LSB + 1)

/******************************************************************************
 * Global Variables
 *****************************************************************************/
/* ADC data valid flag */
static volatile bool g_currentDataValid = false;
static volatile bool g_voltageDataValid = false;
static volatile bool g_extTempDataValid = false;

/* Interrupt configuration structure */
cy_stc_sysint_t dchan0IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_0_IRQn,
    .intrPriority = 2U,
};
cy_stc_sysint_t dchan1IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_1_IRQn,
    .intrPriority = 2U,
};
cy_stc_sysint_t dchan2IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_2_IRQn,
    .intrPriority = 2U,
};
cy_stc_sysint_t isouartIntrConfig =
{
    .intrSrc = (IRQn_Type)isouart_interrupt_IRQn,
    .intrPriority = 2U,
};

/******************************************************************************
 * Function Prototypes
 *****************************************************************************/
static void Dchan0_ISR(void);
static void Dchan1_ISR(void);
static void Dchan2_ISR(void);
static void Enable_Dchan_Interrupt_All(void);
static void Calibrate_Gain_Level_All(uint32_t onDieTemp);
static void Start_Conversion_All(void);
static void Settle_FIR_filter(void);
static int32_t Get_Adc_Result(cy_en_dsadc_convert_mode_t convertMode);
static void Update_Adc_Result(cy_en_dsadc_convert_mode_t convertMode, int32_t adcResult);

/******************************************************************************
 * Function Definitions
 *****************************************************************************/

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *  System entrance point. This function performs
 *  - initial setup of device
 *  - initialize PACSS all blocks
 *  - initialize/enable iso UART
 *  - configure iso UART trigger/interrupt structure
 *  - configure iso UART SRAM data attribute
 *  - initialize iso UART interrupt handler
 *  - initialize PACSS interrupt handler
 *  - initialize PWM as a cyclic temperature measurement trigger
 *  - start ADC conversions
 *  - settle FIR filter
 *  - get ADC results
 *  - process ADC results to current, voltage and temperature value
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int
 *
 *****************************************************************************/
int main(void)
{
    cy_rslt_t result;

    int32_t rawDataCurrent = 0;
    int32_t rawDataVoltage = 0;
    int32_t rawDataTemperature = 0;

    /* Enable global interrupts. */
    __enable_irq();

    /* Initialize the device and board peripherals
     * iso UART and PACSS block initialized in the function with the configuration
     * by following the startup sequence
     */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Init UART */
    cy_stc_scb_uart_context_t uartContext;
    Cy_SCB_UART_Init(CYBSP_UART_HW, &CYBSP_UART_config, &uartContext);
    Cy_SCB_UART_Enable(CYBSP_UART_HW);

    /* Enable iso UART block */
    Cy_ISOUART_Enable(ISOUART);

    /* Trigger/Int structure setup.
     * One of the structure should be initialized with all even disabled
     * and assign its ID to a SRAM which does not require trig/int handling.
     */
    {
        const uint32_t disabledTrigIntStcId = 0UL;
        Cy_ISOUART_NodeConfigTriggerInt(ISOUART,
                                        disabledTrigIntStcId,
                                        CY_ISOUART_EVENT_NONE,
                                        CY_ISOUART_EVENT_NONE,
                                        CY_ISOUART_EVENT_NONE);
    }

    /* Enable PACSS DCHAN0, 1, 2 interrupt and handler */
    Enable_Dchan_Interrupt_All();

    /* Calibrate every gain level assuming on-die temperature is 25 degrees Celsius */
    Calibrate_Gain_Level_All(ROOM_TEMPERATURE);

    /* Start ADC conversion for current, voltage and temperature measurement */
    Start_Conversion_All();

    /* Ignore ADC result until Finite Impulse Response (FIR) filters are settled */
    Settle_FIR_filter();

    for (;;)
    {
        /* Reset the ISOUART watchdog counter.
         * This is just for making WDG handling easier in this example.
         * (force to continue awake isouart PHY after receiving wakeup pulse)
         * Normally the WDG is fed by the host via ISOUART command,
         * so the WDG counter need not cleared by node firmware.
         */
        Cy_ISOUART_NodeSetWdtCount(ISOUART, INITIAL_WDOG_COUNT);

        if (g_currentDataValid)
        {
            g_currentDataValid = false;

            /* Get the shunt voltage and calculate the current across shunt */
            rawDataCurrent = Get_Adc_Result(CURRENT_MEASUREMENT);

            /* Store current result in SRAM */
            Update_Adc_Result(CURRENT_MEASUREMENT, rawDataCurrent);
        }

        if (g_voltageDataValid)
        {
            g_voltageDataValid = false;

            /* Get the battery voltage and calculate high voltage */
            rawDataVoltage = Get_Adc_Result(VOLTAGE_MEASUREMENT);

            /* Store voltage result in SRAM */
            Update_Adc_Result(VOLTAGE_MEASUREMENT, rawDataVoltage);
        }

        if (g_extTempDataValid)
        {
            g_extTempDataValid = false;

            /* Get the sensor voltage and calculate external temperature */
            rawDataTemperature = Get_Adc_Result(EX_TEMP_MEASUREMENT);

            /* Store temperature result in SRAM */
            Update_Adc_Result(EX_TEMP_MEASUREMENT, rawDataTemperature);
        }
    }
}

/******************************************************************************
 * Function Name: Dchan0_ISR
 ******************************************************************************
 * Summary:
 *  Update flag to indicate that new data is valid in the current channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan0_ISR(void)
{
    uint32_t intrStatusDchan0 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN0);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan0))
    {
        g_currentDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN0, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Dchan1_ISR
 ******************************************************************************
 * Summary:
 *  Update flag to indicate that new data is valid in the voltage channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan1_ISR(void)
{
    uint32_t intrStatusDchan1 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN1);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan1))
    {
        g_voltageDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN1, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Dchan2_ISR
 ******************************************************************************
 * Summary:
 *  Update flag to indicate that new data is valid in the temperature channel
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan2_ISR(void)
{
    uint32_t intrStatusDchan2 = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN2);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatusDchan2))
    {
        g_extTempDataValid = true;
    }

    Cy_DSADC_ClearInterrupt(PACSS_DCHAN2, CY_DSADC_INTR_MASK);
}

/******************************************************************************
 * Function Name: Enable_Dchan_Interrupt_All
 ******************************************************************************
 * Summary:
 *  Arrange DCHAN0, 1 and 2 interrupt to trigger interrupt if conversion has done
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Enable_Dchan_Interrupt_All(void)
{
    /* Hook interrupt service routine */
    (void)Cy_SysInt_Init(&dchan0IntrConfig, &Dchan0_ISR);
    (void)Cy_SysInt_Init(&dchan1IntrConfig, &Dchan1_ISR);
    (void)Cy_SysInt_Init(&dchan2IntrConfig, &Dchan2_ISR);

    /* Clearing the PACSS interrupt in NVIC */
    NVIC_ClearPendingIRQ(dchan0IntrConfig.intrSrc);
    NVIC_ClearPendingIRQ(dchan1IntrConfig.intrSrc);
    NVIC_ClearPendingIRQ(dchan2IntrConfig.intrSrc);

    /* Enable interrupt for interrupt controller */
    NVIC_EnableIRQ(dchan0IntrConfig.intrSrc);
    NVIC_EnableIRQ(dchan1IntrConfig.intrSrc);
    NVIC_EnableIRQ(dchan2IntrConfig.intrSrc);

    /* Set mask to enable interrupts to be triggered if each conversion has done */
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN0, CY_DSADC_DCHAN_INTR_DATA_VAL);
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN1, CY_DSADC_DCHAN_INTR_DATA_VAL);
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN2, CY_DSADC_DCHAN_INTR_DATA_VAL);
}

/******************************************************************************
 * Function Name: Calibrate_Gain_Level_All
 ******************************************************************************
 * Summary:
 *  Calibrate the gain and the offset correction values for every gain level
 *
 * Parameters:
 *  uint32_t onDieTemp
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Calibrate_Gain_Level_All(uint32_t onDieTemp)
{
    /* Calibrate AGC gain level for current measurement */
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_2X,   0, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_4X,   1, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_8X,   2, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_16X,  3, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_32X,  4, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_64X,  5, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_128X, 6, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_256X, 7, onDieTemp);
    Cy_DSADC_CalibrateAgcGainLevel(PACSS_MMIO, CY_DSADC_ACHAN0_2TEMP_GAIN_512X, 8, onDieTemp);

    /* Calibrate DCHAN1 gain level for voltage measurement */
    Cy_DSADC_CalibrateAchan1_2TempTrim(PACSS_DCHAN1, CY_DSADC_ACHAN1_2TEMP_GAIN_1X, onDieTemp);

    /* Calibrate DCHAN2 gain level for temperature measurement */
    Cy_DSADC_CalibrateAchan1_ExtTempTrim(PACSS_DCHAN2, onDieTemp);
}

/******************************************************************************
 * Function Name: Start_Conversion_All
 ******************************************************************************
 * Summary:
 *  Initializes the PWM as a trigger for diagnostic measurement and starts
 *  ADC conversions for all channels below.
 *  - ACHAN0/DCHAN0 (current)
 *  - ACHAN1/DCHAN1 (voltage)
 *  - ACHAN1/DCHAN2 (temperature triggered by PWM)
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Start_Conversion_All(void)
{
    /* Initialize PWM as a cyclic temperature measurement trigger */
    Cy_TCPWM_PWM_Init(TEMP_MEAS_TRIG_HW, TEMP_MEAS_TRIG_NUM, &TEMP_MEAS_TRIG_config);
    Cy_TCPWM_PWM_Enable(TEMP_MEAS_TRIG_HW, TEMP_MEAS_TRIG_NUM);

    /* Start the conversion process */
    Cy_DSADC_StartConversionAll(PACSS_MMIO);
    Cy_TCPWM_TriggerStart(TEMP_MEAS_TRIG_HW, TEMP_MEAS_TRIG_MASK);
}

/******************************************************************************
 * Function Name: Settle_FIR_filter
 ******************************************************************************
 * Summary:
 *  Discard first several (number of FIR taps) measurements to settle FIR filter
 *  for DCHAN0 and DCHAN1
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Settle_FIR_filter(void)
{
    uint32_t voltageFilterSettle = 0U;
    uint32_t currentFilterSettle = 0U;

    /* Check if FIR is configured for both DCHAN0 and DCHAN1*/
    if ((NULL != DCHAN0_channel_config.fir) &&
        (NULL != DCHAN1_channel_config.fir))
    {
        /*  ADC result is incorrect the discarded until FIR filters are settled */
        while ((currentFilterSettle < DCHAN0_channel_config.fir->numTaps + 1u) &&
               (voltageFilterSettle < DCHAN1_channel_config.fir->numTaps + 1u))
        {
            if (g_voltageDataValid)
            {
                g_voltageDataValid = false;
                voltageFilterSettle++;
            }

            if (g_currentDataValid)
            {
                g_currentDataValid = false;
                currentFilterSettle++;
            }

            if (g_extTempDataValid)
            {
                g_extTempDataValid = false;
            }
        }
    }
}

/******************************************************************************
 * Function Name: Get_Adc_Result
 ******************************************************************************
 * Summary:
 *  Returns raw ADC result for the specified measurement type
 *  - current with ACHAN0/DCHAN0
 *  - voltage with ACHAN1/DCHAN1
 *  - external temperature with ACHAN1/DCHAN2
 *
 * Parameters:
 *  cy_en_dsadc_convert_mode_t convertMode
 *
 * Return:
 *  int32_t
 *
 *****************************************************************************/
static int32_t Get_Adc_Result(cy_en_dsadc_convert_mode_t convertMode)
{
    switch (convertMode)
    {
        case CURRENT_MEASUREMENT:
            return Cy_DSADC_GetResult(PACSS_DCHAN0);
        case VOLTAGE_MEASUREMENT:
            return Cy_DSADC_GetResult(PACSS_DCHAN1);
        case EX_TEMP_MEASUREMENT:
            return Cy_DSADC_GetResult(PACSS_DCHAN2);
        default:
            return 0;
    }
}

/******************************************************************************
 * Function Name: Update_Adc_Result
 ******************************************************************************
 * Summary:
 *  Write each type of PACSS ADC 32-bit result data into each SRAM address.
 *
 * Parameters:
 *  cy_en_dsadc_convert_mode_t convertMode
 *  int32_t adcResult
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Update_Adc_Result(cy_en_dsadc_convert_mode_t convertMode, int32_t adcResult)
{
    uint16_t resultLsb;
    uint16_t resultMsb;

    resultLsb = (uint16_t)(adcResult & 0xffff);
    resultMsb = (uint16_t)(adcResult >> 16);

    if (CURRENT_MEASUREMENT == convertMode)
    {
        Cy_ISOUART_WriteSramRow16(ISOUART, MULTI_READ_A_REG_ADDR_CURRENT_RESULT_LSB, resultLsb);
        Cy_ISOUART_WriteSramRow16(ISOUART, MULTI_READ_A_REG_ADDR_CURRENT_RESULT_MSB, resultMsb);
    }
    if (VOLTAGE_MEASUREMENT == convertMode)
    {
        Cy_ISOUART_WriteSramRow16(ISOUART, MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_LSB, resultLsb);
        Cy_ISOUART_WriteSramRow16(ISOUART, MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_MSB, resultMsb);
    }
    if (EX_TEMP_MEASUREMENT == convertMode)
    {
        Cy_ISOUART_WriteSramRow16(ISOUART, MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_LSB, resultLsb);
        Cy_ISOUART_WriteSramRow16(ISOUART, MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_MSB, resultMsb);
    }
}

/* [] END OF FILE */
