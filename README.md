# PSOC&trade; 4 HV: PACSS I-V-T result transmission using iso UART (node)

This code example demonstrates the measurement of current, voltage, and temperature using the precision analog channel subsystem (PACSS) delta-sigma ADC on the PSOC&trade; 4 HVPA family and publishing the raw 32-bit ADC results to the iso UART SRAM for host access.

As an example of a battery management system (BMS) use case, the node device performs the following:
- Continuous current and voltage sampling at 7.8 ksps (DCHAN0 and DCHAN1)
- Periodic temperature sampling at 15 Hz, triggered via TCPWM (DCHAN2)
- Stores raw 32-bit ADC results in the iso UART SRAM window for the host to read via the multi-read command

The firmware performs an initial calibration (assuming 25&deg;C room temperature), starts ADC conversions, discards initial samples while the FIR filters settle, and then continuously updates the latest results in iso UART SRAM.

[PACSS I-V-T result transmission using iso UART (host)](https://github.com/Infineon/mtb-example-ce242036-bms-isouart-communication-host) is the companion host example that reads and converts these raw results into physical values.

[View this README on GitHub.](https://github.com/Infineon/mtb-example-ce241948-bms-isouart-communication-node)

[Provide feedback on this code example.](https://yourvoice.infineon.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyNDE5NDgiLCJTcGVjIE51bWJlciI6IjAwMi00MTk0OCIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IDQgSFY6IFBBQ1NTIEktVi1UIHJlc3VsdCB0cmFuc21pc3Npb24gdXNpbmcgaXNvIFVBUlQgKG5vZGUpIiwicmlkIjoic29yYS5zYXRvQGluZmluZW9uLmNvbSIsIkRvYyB2ZXJzaW9uIjoiMS4wLjAiLCJEb2MgTGFuZ3VhZ2UiOiJFbmdsaXNoIiwiRG9jIERpdmlzaW9uIjoiTUNEIiwiRG9jIEJVIjoiQVVUTyIsIkRvYyBGYW1pbHkiOiJBVVRPIFBTT0MifQ==)


## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.7 or later (tested with v3.7)
- Board support package (BSP) minimum required version: 3.1.0
- Programming language: C
- Associated parts: [PSOC&trade; 4 HV MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/psoc-4-hv-m0)


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.50.2 (`IAR`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; 4 HVPA-SPM 1.0 Evaluation Kit](https://www.infineon.com/design-resources/finder-selection-tools/evaluation-board) (`KIT_PSOC-HVPA-SPM1_LITE`) – Default value of `TARGET`


## Hardware setup

This code example requires two boards connected via the iso UART interface: one programmed as the **node** (this example) and the other as the **host**.

Program the [PACSS I-V-T result transmission using iso UART (host)](https://github.com/Infineon/mtb-example-ce242036-bms-isouart-communication-host) companion host example on the host board.

Connect the iso UART differential signal lines (IFL/IFH) between the host and node boards using the iso UART-dedicated jumper included in the kit. The default topology is **Master-On-Top (MOT)**, where the host's Low interface connects to the node's High interface.

Set the jumper J6 on the KIT_PSOC-HVPA-SPM1_LITE node board to select the temperature sensor input to thermistor or potentiometer.

> **Note:** Some of the PSOC&trade; 4 HV kits ship with KitProg2 installed. ModusToolbox&trade; requires KitProg3. Before using this code example, make sure that the board is upgraded to KitProg3. The tool and instructions are available in the [Firmware Loader](https://github.com/Infineon/Firmware-loader) GitHub repository. If you do not upgrade, you will see an error like "unable to find CMSIS-DAP device" or "KitProg firmware is out of date".


## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This example requires no additional software or tools.


## Using the code example


### Create the project

The ModusToolbox&trade; tools package provides the Project Creator as both a GUI tool and a command line tool.

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by this code example. See [Supported kits](#supported-kits-make-variable-target)

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>


<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[PACSS I-V-T result transmission using iso UART (node)](https://github.com/Infineon/mtb-example-ce241948-bms-isouart-communication-node)" application with the desired name "PACSS_I_V_T_result_transmission_using_iso_UART_node" configured for the *KIT_PSOC-HVPA-SPM1_LITE* BSP into the specified working directory, *C:/mtb_projects*:

   ```
   project-creator-cli --board-id KIT_PSOC-HVPA-SPM1_LITE --app-id mtb-example-ce241948-bms-isouart-communication-node --user-app-name PACSS_I_V_T_result_transmission_using_iso_UART_node --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
---------|-------------|-----------
`--board-id` | Defined in the <id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id`   | Defined in the <id> field of the [CE](https://github.com/Infineon?q=ce-manifest&type=&language=&sort=) manifest | Required
`--target-dir`| Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name`| Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf)

</details>


### Open the project

After the project has been created, you can open it in your preferred development environment.


<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>


<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>


<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>


<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>


<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>


## Operation

1. Connect both boards to your PC using the provided USB cables through their respective KitProg3 USB connectors

2. Connect the iso UART differential signal lines between the host and node boards using the iso UART jumper cable included in the kit

3. Program the node board (this example) using one of the following:

   <details><summary><b>Using Eclipse IDE</b></summary>

      1. Select the application project in the Project Explorer

      2. In the **Quick Panel**, scroll down, and click **\<Application Name> Program (KitProg3_MiniProg4)**
   </details>


   <details><summary><b>In other IDEs</b></summary>

   Follow the instructions in your preferred IDE.
   </details>


   <details><summary><b>Using CLI</b></summary>

     From the terminal, execute the `make program` command to build and program the application using the default toolchain to the default target. The default toolchain is specified in the application's Makefile but you can override this value manually:
      ```
      make program TOOLCHAIN=<toolchain>
      ```

      Example:
      ```
      make program TOOLCHAIN=GCC_ARM
      ```
   </details>

4. After programming, the node application starts automatically and waits for a wake-up sequence from the host

5. Program the host board with the companion code example [PACSS I-V-T result transmission using iso UART (host)](https://github.com/Infineon/mtb-example-ce242036-bms-isouart-communication-host)

6. Open a terminal program and select the KitProg3 COM port for the host board. Set the serial port parameters to 8N1 and 115200 baud

7. After programming, the host application starts automatically and performs the wake-up, enumeration, and multi-read configuration sequence

8. Confirm that the terminal output displays measured current, voltage, and temperature values, refreshing every 500 ms intervals:

   ```
   Current value    : 0.12 [mA]
   Voltage value    : 3.3 [V]
   External Temp    : 25.1 [degree]
   ```

9. On the node board, rotate the potentiometer to change the current and voltage input. If the temperature sensor input is switched to the thermistor (via jumper J6), the temperature value reflects the actual external temperature


## Debugging

You can debug the example to step through the code.


<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

</details>


<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>


## Design and implementation

### Overview

This code example implements the iso UART node (slave) side for a BMS measurement. The node measures current, voltage, and external temperature using the PACSS delta-sigma ADC, stores the raw 32-bit results in the iso UART SRAM, and makes them available for the host to read via the multi-read command.


### Features

- PACSS delta-sigma ADC measurement on three channels:
  - Current (DCHAN0): Continuous sampling at 7.8 ksps using ACHAN0
  - Voltage (DCHAN1): Continuous sampling at 7.8 ksps using ACHAN1
  - External temperature (DCHAN2): Single-shot sampling at 15 Hz triggered by TCPWM using ACHAN1
- Automatic Gain Control (AGC) on the current measurement channel for wide dynamic range (9 gain levels from 2&times; to 512&times;)
- 16-tap FIR digital filter on current and voltage channels for noise reduction
- Gain and offset calibration using SFlash factory calibration data
- iso UART node operation with SRAM-based data exchange for host multi-read access

**Figure 1. Software flowchart**

![](images/sw_flowchart.png)


### iso UART node initialization

The iso UART node is initialized during the `cybsp_init()` function with the configuration generated by the Device Configurator. The key iso UART node configuration parameters are:

**Table 1. iso UART node configuration parameters**

Parameter      | Value                        | Description
:------------- | :--------------------------- | :---------------------------------------------------------------------
CRC policy     | `CY_ISOUART_CRC8_SAE_J1850` | CRC-8 polynomial per SAE J1850
Block ID       | Disabled                     | Block ID addressing is not used on the node side
Base address A | 32 (0x20)                    | Starting SRAM address for multi-read region A (ADC data)
Base address B | 64 (0x40)                    | Starting SRAM address for multi-read region B (**reserved in this code example**)

<br>

After initialization, the `Cy_ISOUART_Enable()` function enables the iso UART block.


### PACSS initialization

The PACSS block initialization requires a specific startup sequence described in the "Startup timing requirements" section of the architecture reference manual. The `Cy_DSADC_Init()` function handles this startup sequence and initializes the sequencer, analog channels (ACHAN), digital channels (DCHAN), AGC, HPBGR, and other PACSS subsystems. This function is called during `cybsp_init()` initialization.

The key PACSS channel configuration is:

**Table 2. PACSS channel configuration**

Parameter              | DCHAN0 (current)       | DCHAN1 (voltage)       | DCHAN2 (temperature)
:--------------------- | :--------------------- | :--------------------- | :----------------------
Analog channel         | ACHAN0                 | ACHAN1                 | ACHAN1 (shared)
Conversion mode        | Continuous             | Continuous             | Single-shot
Priority               | Primary                | Primary                | Secondary
Stage 1 decimation     | 64                     | 64                     | 64
Stage 2 decimation     | 6                      | 6                      | 1
SINC mode              | SINC3                  | SINC3                  | &ndash;
AGC                    | Enabled (9 levels)     | Disabled               | Disabled
FIR filter             | 16-tap                 | 16-tap                 | None
V<sub>REF</sub> high   | VREFH (1.2 V)          | VREFH (1.2 V)          | VTS_REF (1.1 V)
Anti-aliasing filter   | Enabled                | Short on select        | Short on select
Averaging              | &ndash;                | 4-sample average       | Accumulate
Effective sample rate  | 7.8 ksps               | 7.8 ksps               | 15 Hz (PWM-triggered)

<br>

> **Note:** DCHAN1 and DCHAN2 share ACHAN1. DCHAN1 is configured as the primary channel (continuous), while DCHAN2 is the secondary channel (single-shot). When the TCPWM triggers DCHAN2, it temporarily uses ACHAN1 for one conversion before returning control to DCHAN1.


### Interrupt initialization

After peripheral initialization, the firmware registers and enables interrupt service routines for each DCHAN channel:

**Table 3. Interrupt service routines**

ISR            | IRQ source                     | Priority | Action
:------------- | :----------------------------- | :------- | :-----------------------------------------
`Dchan0_ISR`   | `pacss_interrupts_dch_0_IRQn`  | 2        | Sets `g_currentDataValid` flag on data valid
`Dchan1_ISR`   | `pacss_interrupts_dch_1_IRQn`  | 2        | Sets `g_voltageDataValid` flag on data valid
`Dchan2_ISR`   | `pacss_interrupts_dch_2_IRQn`  | 2        | Sets `g_extTempDataValid` flag on data valid

<br>

Each ISR checks the `CY_DSADC_DCHAN_INTR_DATA_VAL` interrupt status and clears the interrupt after handling.


### iso UART trigger/interrupt structure configuration

The iso UART can monitor specific SRAM rows for access events, such as early read, late read, or write, using trigger/interrupt structures (`ISOUART_TRIG_INT_STRUCTx`, ID `x` = 0 to 17). Each structure can configure:
- Trigger on a selected event type
- Primary interrupt on a selected event type
- Secondary interrupt on a selected event type

The example configures:
- **Trigger/Interrupt structure ID 0**: All events disabled (no trigger, no primary interrupt, no secondary interrupt). This serves as a default structure for SRAM rows that do not require interrupt or trigger handling.

> **Note:** In this code example, no iso UART interrupt is enabled. The iso UART interrupt handler and interrupt enablement are not implemented. The `isouartIntrConfig` variable is declared but unused.


### Gain level calibration

The gain correction and offset correction values for every AGC gain level are calibrated using factory calibration data stored in SFlash. The code example uses `ROOM_TEMPERATURE = 0x01900000` (25&deg;C in 12.20 fixed-point format) as the on-die temperature assumption. Adjust this value if the actual on-die temperature at startup differs.

For the current measurement channel (ACHAN0), nine gain levels (2&times; through 512&times;) are calibrated via `Cy_DSADC_CalibrateAgcGainLevel()`. For the voltage measurement channel (DCHAN1), a single gain level (1&times;) is calibrated via `Cy_DSADC_CalibrateAchan1_2TempTrim()`. For the external temperature channel (DCHAN2), calibration is performed via `Cy_DSADC_CalibrateAchan1_ExtTempTrim()`.


### ADC triggering

Current (ACHAN0/DCHAN0) and voltage (ACHAN1/DCHAN1) conversions are started by `Cy_DSADC_StartConversionAll()` and proceed continuously. External temperature (ACHAN1/DCHAN2) is triggered cyclically by the TCPWM PWM at 15 Hz (period = 25000, prescaler = DIV_BY_64). The PWM is started by `Cy_TCPWM_TriggerStart()`.


### FIR filter settling

After conversions start, the first several measurement results (equal to the number of FIR taps) are discarded while the FIR filter settles. In this code example, the FIR filter has 16 taps, so the first 16 results from DCHAN0 and DCHAN1 are discarded. DCHAN2 has no FIR filter, but its data-valid flag is also cleared during this settling period.


### iso UART watchdog counter

The iso UART watchdog counter is reset in the main loop by `Cy_ISOUART_NodeSetWdtCount()`. This keeps the iso UART PHY awake after receiving the wake-up pulse from the host. In a production system, the host typically feeds the watchdog via iso UART commands, so the node firmware would not need to clear it.


### ADC result acquisition and transmission

Each DCHAN interrupt service routine sets a flag (`g_currentDataValid`, `g_voltageDataValid`, or `g_extTempDataValid`) when a conversion completes. In the main loop, the firmware checks each flag; when set, it clears the flag, reads the raw 32-bit ADC result via `Get_Adc_Result()`, and writes the result as two 16-bit rows (LSB then MSB) to the iso UART SRAM via `Update_Adc_Result()`. The host reads these values using the multi-read command.


### Conversion sequence

**Figure 2. Conversion sequence**

![](images/conversion_sequence.png)

With the default configuration, current measurement (DCHAN0) and voltage measurement (DCHAN1) proceed continuously at 7.8 ksps. Temperature measurement (DCHAN2) runs in single-shot mode, cyclically triggered by the TCPWM PWM at 15 Hz.


### iso UART SRAM address map

Each 32-bit ADC result is split into two 16-bit SRAM rows (LSB then MSB). The base address A (`ISOUART_NODE_config.baseAddressA` = 0x20) defines the start of the multi-read region A.

**Table 4. iso UART SRAM address map**

16-bit row      | Address | Macro
:-------------- | :------ | :-------------------------------------------
Current LSB     | 0x20    | `MULTI_READ_A_REG_ADDR_CURRENT_RESULT_LSB`
Current MSB     | 0x21    | `MULTI_READ_A_REG_ADDR_CURRENT_RESULT_MSB`
Voltage LSB     | 0x22    | `MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_LSB`
Voltage MSB     | 0x23    | `MULTI_READ_A_REG_ADDR_VOLTAGE_RESULT_MSB`
Temperature LSB | 0x24    | `MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_LSB`
Temperature MSB | 0x25    | `MULTI_READ_A_REG_ADDR_EX_TEMP_RESULT_MSB`

<br>


### Resources and settings

**Table 5. Application resources**

Resource | Alias/object   | Purpose
:------- | :------------- | :----------------------------------------------------------------------------
PACSS    | PACSS          | Delta-Sigma ADC for current, voltage, and temperature measurement
iso UART | ISOUART        | Galvanically isolated UART for SRAM-based data exchange with the host
TCPWM    | TEMP_MEAS_TRIG | PWM generating a 15 Hz cyclic trigger for temperature measurement (DCHAN2)

<br>


## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN230264](https://documentation.infineon.com/psoc4atv/docs/ygz1669348171791) – Getting started with PSOC&trade; HVPA family <br> [AN230370](https://documentation.infineon.com/psoc4atv/docs/ukh1669348716746) – Precision analog channel subsystem in PSOC&trade; 4 HVPA family <br> [AN0034](https://www.infineon.com/row/public/documents/10/42/infineon-an0034-getting-started-with-psoc-4-hv-ms-mcus-in-modustoolbox-applicationnotes-en.pdf) – Getting started with PSOC&trade; 4 HVMS and PSOC&trade; 4 HVPA MCUs in ModusToolbox&trade;
Code examples  | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 4 HVPA MCU reference manuals](https://documentation.infineon.com/psoc4atv/docs/vkg1670389100008) <br>[PSOC&trade; 4 HVPA datasheets](https://documentation.infineon.com/psoc4atv/docs/rsd1669346756301)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL)<br> [mtb-hal-cat2](https://github.com/Infineon/mtb-hal-cat2) – Hardware Abstraction Layer (HAL) library
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE241948* - *PSOC&trade; 4 HV: PACSS I-V-T result transmission using iso UART (node)*

 Version | Description of change
 ------- | ---------------------
 1.0.0   | New code example
<br>


All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

(c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is owned by Infineon Technologies AG or one of its affiliates ("Infineon") and is protected by and subject to worldwide patent protection, worldwide copyright laws, and international treaty provisions. Therefore, you may use this Software only as provided in the license agreement accompanying the software package from which you obtained this Software. If no license agreement applies, then any use, reproduction, modification, translation, or compilation of this Software is prohibited without the express written permission of Infineon.
<br>
Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR MERCHANTABILITY. Infineon reserves the right to make changes to the Software without notice. You are responsible for properly designing, programming, and testing the functionality and safety of your intended application of the Software, as well as complying with any legal requirements related to its use. Infineon does not guarantee that the Software will be free from intrusion, data theft or loss, or other breaches (“Security Breaches”), and Infineon shall have no liability arising out of any Security Breaches. Unless otherwise explicitly approved by Infineon, the Software may not be used in any application where a failure of the Product or any consequences of the use thereof can reasonably be expected to result in personal injury.