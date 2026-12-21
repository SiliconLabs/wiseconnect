# BLE - Power Save

## High-Level Overview

SiWx91x BLE Power Save example: configure advertising and connected power save with sleep profiles on SoC, PSRAM, and NCP modes via Simplicity Studio or Keil.

## Table of Contents

- [BLE - Power Save](#ble---power-save)
  - [High-Level Overview](#high-level-overview)
  - [Table of Contents](#table-of-contents)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [NCP Mode: Host Application and Project Files](#ncp-mode-host-application-and-project-files)
    - [Setup Diagram](#setup-diagram)
  - [Steps to Run Demo](#steps-to-run-demo)
    - [Getting Started](#getting-started)
      - [Instructions for Simplicity Studio IDE and Silicon Labs Devices (SoC and NCP Modes)](#instructions-for-simplicity-studio-ide-and-silicon-labs-devices-soc-and-ncp-modes)
      - [Instructions for Keil IDE and STM32F411RE MCU (NCP Mode)](#instructions-for-keil-ide-and-stm32f411re-mcu-ncp-mode)
    - [Configuration and Setup](#configuration-and-setup)
    - [Power Save Configuration](#power-save-configuration)
    - [Steps for Execution](#steps-for-execution)
      - [Instructions for Simplicity Studio IDE and Silicon Labs Devices (SoC and NCP Modes)](#instructions-for-simplicity-studio-ide-and-silicon-labs-devices-soc-and-ncp-modes-1)
      - [Instructions for Keil IDE and STM32F411RE MCU](#instructions-for-keil-ide-and-stm32f411re-mcu)
    - [Current Consumption Measurement](#current-consumption-measurement)
  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs and Get Support](#report-bugs-and-get-support)
  
## Purpose/Scope

This application demonstrates how to configure SiWx91x in power save profile in Advertising mode & Connected mode.

## Prerequisites/Setup Requirements

### Hardware Requirements

- Windows PC.
- SiWx91x Wi-Fi Evaluation Kit.
- SoC Mode
  - Silicon Labs [[BRD4002B](https://www.silabs.com/development-tools/wireless/wireless-pro-kit-mainboard?tab=overview) + [BRD4338A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4338a-wifi-6-bluetooth-le-soc-radio-board?tab=overview) / [BRD4343A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343a-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview) / [BRD4343C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343c-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)]
  - Kits
    - SiWG917 Dev Kit [BRD2605B]
    - SiWx917 AC1 Module Explorer Kit [BRD2708A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-ek2708a-explorer-kit)
  - PSRAM Mode:  
    - Silicon Labs [[BRD4002B](https://www.silabs.com/development-tools/wireless/wireless-pro-kit-mainboard?tab=overview) + [BRD4342A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx91x-rb4342a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)]
- NCP Mode:
  - Silicon Labs [BRD4186C](https://www.silabs.com/development-tools/wireless/xg24-rb4186c-efr32xg24-wireless-gecko-radio-board?tab=overview)
  - Host MCU Eval Kit. This example has been tested with:
  - Silicon Labs [WSTK + EFR32MG21](https://www.silabs.com/development-tools/wireless/efr32xg21-bluetooth-starter-kit)
  - NCP Expansion Kit with NCP Radio boards
    - [[BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview) + [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) / [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) / [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview)]
  - STM32F411RE MCU
     - [STM32F411RE](https://www.st.com/en/microcontrollers-microprocessors/stm32f411re.html) MCU
     - NCP Radio Board (BRD4346A + BRD8045C)
  - Interface and host MCU supported
    - SPI : EFR32 and STM32
    - UART : EFR32
- Power Analyzer

### Software Requirements

- Simplicity Studio (to be used with Silicon Labs MCU)
- Keil IDE (to be used with STM32F411RE MCU)
- Serial Terminal - [Docklight](https://docklight.de/)/[Tera Term](https://ttssh2.osdn.jp/index.html.en) (to be used with Keil IDE)
- Download and install the Silicon Labs [Simplicity Connect App (formerly EFR Connect App) or other BLE Central/Peripheral app.](https://www.silabs.com/developers/simplicity-connect-mobile-app ) in the android smart phones for testing BLE applications. Users can also use their choice of BLE apps available in Android/iOS smart phones.

### NCP Mode: Host Application and Project Files

| Mode       | Host / target                                                                           | Project file (this example folder)                        |
|------------|-----------------------------------------------------------------------------------------|-----------------------------------------------------------|
| SoC        | Application runs on SiWx91x.                                                            | `siwx91x_bluetooth_le_soc_power_save_freertos.slcp`       |
| PSRAM      | Application runs on SiWx91x with PSRAM-capable radio board.                             | `siwx91x_bluetooth_le_soc_power_save_freertos_psram.slcp` |
| NCP (SPI)  | Application runs on **EFR32** host; SiWx917 is the network co-processor over **SPI**.   | `siwx91x_bluetooth_le_host_power_save_freertos_spi.slcp`  |
| NCP (UART) | Application runs on **EFR32** host; SiWx917 NCP over **UART**.                          | `siwx91x_bluetooth_le_host_power_save_freertos_uart.slcp` |

Open the `.slcp` file for your kit from `examples/snippets/ble/siwx91x_bluetooth_le_power_save_freertos/` in Simplicity Studio. For NCP, follow [Getting started with NCP mode](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-ncp-mode).

### Setup Diagram

  ![Figure: Setup Diagram for Power Save example](resources/readme/ble_power_save_soc_ncp.png)

## Steps to Run Demo

### Getting Started

#### Instructions for Simplicity Studio IDE and Silicon Labs Devices (SoC and NCP Modes)

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

For details on the project folder structure, see the [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure) page.

#### Instructions for Keil IDE and STM32F411RE MCU (NCP Mode)

  - Install the [Keil IDE](https://www.keil.com/).
  - Download [WiSeConnect SDK](https://github.com/SiliconLabs/wiseconnect)
  - Update the device's connectivity firmware as mentioned [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-ncp-mode).
  - Connect the SiWx91x NCP to STM32F411RE Nucleo Board following the below steps:
  - Connect the male Arduino compatible header on carrier board to female Arduino compatible header on STM32F411RE Nucleo board.
  - Mount the NCP Radio board (BRD4346A) onto the radio board socket available on the base board (BRD8045C).
  - After connecting all the boards, the setup should look like the image shown below:

  ![Figure: Setup](resources/readme/stm32_setup.png)

  - Connect the setup to the computer.
  - **Note:** To compile the Keil examples, download the Gecko SDK and place WiSeConnect in its `extension` folder as `gecko-sdk/extension/wiseconnect`. A directory junction or symbolic link also works. Open the `.uvprojx` file from that path only.
  - Open the BLE Power Save µVision project - **siwx91x_bluetooth_le_power_save_freertos.uvprojx** by navigating to **Gecko SDK → extension → wiseconnect → examples → snippets → ble → siwx91x_bluetooth_le_power_save_freertos → keil_project**.

### Configuration and Setup

The application can be configured to suit your requirements and development environment. Read through the following sections and make any changes needed.

- Open `ble_config.h` file and update/modify following macros

   
  - `BLE_ROLE` refers to the SiWx91x device role, valid configurations are `PERIPHERAL_ROLE`, `CENTRAL_ROLE & DUAL_ROLE`.
    ```c
    #define BLE_ROLE    PERIPHERAL_ROLE
    ```
   
  - Remote Peripheral device parameters:
    - `RSI_BLE_DEV_ADDR_TYPE` refers to the address type of the remote device to connect.
    - Based on address type of remote device, valid configurations are `LE_RANDOM_ADDRESS` and `LE_PUBLIC_ADDRESS`
      ```c
	    #define RSI_BLE_DEV_ADDR_TYPE             LE_PUBLIC_ADDRESS 
      ```
    - `RSI_BLE_DEV_ADDR` refers to the address of the remote device to connect.
      ```c
      #define RSI_BLE_DEV_ADDR                               "00:1E:7C:25:E9:4D" 
      ```
    - `RSI_REMOTE_DEVICE_NAME` refers to the name of remote device to which Silicon Labs device has to connect.
      ```c
      #define RSI_REMOTE_DEVICE_NAME                         "SILABS_DEV" 
      ```
  
    > **Note:** you required to configure either the `RSI_BLE_DEV_ADDR` or `RSI_REMOTE_DEVICE_NAME` of the remote device.

#### Power Save Configuration

  - Configure `ENABLE_NWP_POWER_SAVE` parameter to enable power save mode.  
  
    ```c
    #define ENABLE_NWP_POWER_SAVE              1
    ```
   
    > **Note:** If you are using the NCP-EXP-Board, refer the "**Powersave functionality with NCP expansion board**" section  the *Getting started with SiWx91x NCP* guide.

  - `PSP_TYPE` refers power save profile type.
    ```c
    #define PSP_TYPE                             RSI_MAX_PSP
    ```
    The Silicon Labs device supports following power save profile types in BTLE mode,
    - **RSI_MAX_PSP (0):** In this mode, the Silicon Labs device will be in Maximum power save mode. i.e Device will wake up for every DTIM beacon and do data Tx and Rx.

  - `PSP_MODE` refers power save profile mode. 
    ```c
    #define PSP_MODE                             RSI_SLEEP_MODE_2
    ```
    The Silicon Labs device supports following power modes in BTLE,
   
    - **RSI_ACTIVE (0):** In this mode, the Silicon Labs device is active and power save is disabled.
   
    - **RSI_SLEEP_MODE_2 :** This mode is applicable when the Silicon Labs device is in Advertising state as well as in connected state. In this sleep mode, SoC will go to sleep based on GPIO handshake, therefore handshake is required before sending data to the Silicon Labs device.
   
    - **RSI_SLEEP_MODE_8 :** In this power mode, the Silicon Labs device goes to power save when it is in the unassociated state with the remote device. In this sleep mode, SoC will go to sleep based on Message exchange, therefore handshake is required before sending the command to the Silicon Labs device.     
   
    > **Note:** Default `RSI_SLEEP_MODE_2` with `MAX_PSP` is configured in the application.

> **Note:** "Opermode command parameters" are set with desired configuration in app.c.	

> **Note:** `ble_config.h` and `app.c` files are already set with desired configuration in respective example folders you need not change for each example.

> **Note:** This application doesn't have provision to update the PHY

> **Note**: For recommended settings, please refer the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

### Steps for Execution

#### Instructions for Simplicity Studio IDE and Silicon Labs Devices (SoC and NCP Modes)

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application in Studio.
- Flash, run and debug the application.

#### Instructions for Keil IDE and STM32F411RE MCU

- Build the application.
- Set the Docklight up by connecting STM32's Serial COM port. This enables you to view the application prints.
- Flash, run and debug the application.

Follow the steps for successful execution of the program:

> **Note:** The provided mobile screenshots are from the 2.8.1 version of the Simplicity Connect App(formerly EFR Connect App), it is recommended to use the latest version.

1. After you run the program, the Silicon Labs device would be in Advertising state with configured power save the profile.

2. Connect any serial console for prints.

3. The Silicon Labs device will go to sleep and wakes up for every advertising interval and goes back to sleep after advertising. See the following image for power save cycle in advertising mode.

    ![Power Save Cycle in Advertising mode](resources/readme/ble_ps_conn_adv_soc.png)       

4. Open an Simplicity Connect App (formerly EFR Connect App) in the Smartphone and do Scan.

5. In the App, Silicon Labs device will appear with the name configured in the macro RSI_BLE_LOCAL_NAME i.e. "SILABS_DEVICE".

    ![](resources/readme/blepowersaveadvertising.png) 

6. Initiate connection from the mobile App.

7. After successful connection, user can see the connected state in Simplicity Connect App(formerly EFR Connect App) and also check the default services by the Silicon Labs device. 

    ![](resources/readme/blepowersavedeviceconnection1.png) 

    ![](resources/readme/blepowersavedeviceconnection2.png) 

8. After successful connection, Silicon Labs device goes to sleep and wakes up for every connection interval. Check the following image for power save cycle after connection.
> **Note:** : Here connection interval is 200ms

   ![](resources/readme/ble_ps_conn_soc.png)    

9. After successful program execution, if the Silicon Labs device is configured in PERIPHERAL_ROLE , the prints in teraterm looks as shown below.

> **Note:**
>- Default configuration of connection interval of Central device (smartphone) is 18 ms. So, the Silicon Labs device  will wake up for every 18 ms sec and goes back to sleep after advertise.
>- Above power save profile image capture when it is in the idle state after successful connection. So, the user may not get same profile as shown above image.
It will vary based on the traffic.

10. Refer the following image for console prints:

    ![Application Prints Soc](resources/readme/output1.png)
    ![Application Prints Soc](resources/readme/output2.png)

### Current Consumption Measurement

- **NCP**      
   - A Power meter can be used to measure the current consumption of SiWx91x NCP module.    

      ![Figure: Current consumption for NCP mode Power Save Standby Example](resources/readme/blepowersavecurrentmeasurementpins.png)     
   - Negative probe of power meter should be connected to J2.1 pin and the positive probe should be connected to J2.2 pin.    
   -  Average current consumption of SiWx91x NCP module as measured with a power-meter.  

      ![NCP current consumption as measured with power meter](resources/readme/ble_ps_conn_adv_ncp.png)

- **SoC**

   - Refer [AEM measurement](https://docs.silabs.com/) section in ***Getting Started with SiWx91x SoC*** guide for measuring current consumption of SiWx91x SoC module. 

      ![SoC current consumption measured using energy profiler](resources/readme/ble_ps_conn_adv_soc.png) 

- **PSRAM**

   - Refer [AEM measurement](https://docs.silabs.com/) section in ***Getting Started with SiWx91x PSRAM*** guide for measuring current consumption of SiWx91x PSRAM module.    

      ![PSRAM current consumption measured using energy profiler](resources/readme/ble_ps_conn_adv_psram.png) 
 
> **NOTE:** 
> - The measured current may vary if the scenario is performed in open environment. 

## Troubleshooting

If you encounter issues while running the BLE Power Save example, check the following:

- Ensure the correct radio board is connected and the connectivity firmware is up to date.
- Verify `ENABLE_NWP_POWER_SAVE` is set to `1` to activate power save.
- Confirm `BLE_ROLE` matches your test scenario (PERIPHERAL, CENTRAL, or DUAL).
- For NCP mode using the NCP-EXP-Board, follow the "Powersave functionality with NCP expansion board" section in the *Getting started with SiWx91x NCP* guide.
- When connecting in CENTRAL role, ensure `RSI_BLE_DEV_ADDR` / `RSI_REMOTE_DEVICE_NAME` and `RSI_BLE_DEV_ADDR_TYPE` match the remote peripheral.
- `PSP_MODE` must be `RSI_SLEEP_MODE_2` or `RSI_SLEEP_MODE_8`; `RSI_ACTIVE` disables power save entirely.
- For current-consumption measurements in NCP mode, verify the power meter probes are connected to J2.1 (negative) and J2.2 (positive) and no other loads are powered from the board.

## Resources

- [WiSeConnect Getting Started Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [WiSeConnect API Reference Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-api-reference-guide-si91x-driver/)
- [Simplicity Connect Mobile App](https://www.silabs.com/developers/simplicity-connect-mobile-app)

## Report Bugs and Get Support

Report issues and get help from the Silicon Labs community:

- [Silicon Labs Community](https://www.silabs.com/community)