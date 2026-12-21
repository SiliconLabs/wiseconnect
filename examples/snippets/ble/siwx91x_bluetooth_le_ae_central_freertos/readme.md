# BLE - AE Central

## High-Level Overview

SiWx91x BLE AE Central example: scan on 1M and Coded PHY with two scan sets and connect to Extended Advertising peripherals. Supports SoC, PSRAM, NCP modes via Simplicity Studio or Keil.

## Table of Contents

- [BLE - AE Central](#ble---ae-central)
  - [High-Level Overview](#high-level-overview)
  - [Table of Contents](#table-of-contents)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [NCP mode: host application and project files](#ncp-mode-host-application-and-project-files)
    - [Setup Diagram](#setup-diagram)
      - [SoC Mode :](#soc-mode-)
  - [Steps to Run Demo](#steps-to-run-demo)
   - [Getting Started](#getting-started)
      - [Instructions for Simplicity Studio IDE and Silicon Labs devices (SoC and NCP Modes)](#instructions-for-simplicity-studio-ide-and-silicon-labs-devices-soc-and-ncp-modes)
      - [Instructions for Keil IDE and STM32F411RE MCU (NCP Mode)](#instructions-for-keil-ide-and-stm32f411re-mcu-ncp-mode)
   - [Configuration and Setup](#configuration-and-setup)
   - [Steps for Execution](#steps-for-execution)
      - [Instructions for Simplicity Studio IDE and Silicon Labs devices (SoC and NCP Modes)](#instructions-for-simplicity-studio-ide-and-silicon-labs-devices-soc-and-ncp-modes-1)
      - [Instructions for Keil IDE and STM32F411RE MCU](#instructions-for-keil-ide-and-stm32f411re-mcu)
  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs and Get Support](#report-bugs-and-get-support)
  - [Limitations for this App](#limitations-for-this-app)

## Purpose/Scope

This application demonstrates how to configure SiWx91x in Advertising Extended cental mode . It has 2 scan set and it is able scan both 1Mbps and coded PHY.

## Prerequisites/Setup Requirements

### Hardware Requirements

- Windows PC
- SoC Mode:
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
    - SPI : EFR32
    - UART : EFR32

- Smartphone configured as BLE peripheral which supports extended advertising 

### Software Requirements

- Simplicity Studio IDE (to be used with Silicon Labs MCU)
- Keil IDE (to be used with STM32F411RE MCU)
- Serial Terminal - [Docklight](https://docklight.de/)/[Tera Term](https://ttssh2.osdn.jp/index.html.en) (to be used with Keil IDE)
- Download and install the Silicon Labs [Simplicity Connect App(formerly EFR Connect App) or other BLE Central/Peripheral app.](https://www.silabs.com/developers/simplicity-connect-mobile-app ) in the android smart phones for testing BLE applications. Users can also use their choice of BLE apps available in Android/iOS smart phones.

### NCP mode: host application and project files

| Mode       | Host / target                                                                           | Project file (this example folder)   |
|------------|-----------------------------------------------------------------------------------------|--------------------------------------|
| SoC        | Application runs on SiWx91x.                                                            | `siwx91x_bluetooth_le_soc_ae_central_freertos.slcp`            |
| PSRAM      | Application runs on SiWx91x with PSRAM-capable radio board.                             | `siwx91x_bluetooth_le_soc_ae_central_freertos_psram.slcp`          |
| NCP (SPI)  | Application runs on **EFR32** host; SiWx917 is the network co-processor over **SPI**.   | `siwx91x_bluetooth_le_host_ae_central_freertos_spi.slcp`            |
| NCP (UART) | Application runs on **EFR32** host; SiWx917 NCP over **UART**.                          | `siwx91x_bluetooth_le_host_ae_central_freertos_uart.slcp`       |

Open the `.slcp` for your kit from `examples/snippets/ble/siwx91x_bluetooth_le_ae_central_freertos/` in Simplicity Studio. For NCP, follow [Getting started with NCP mode](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-ncp-mode).

### Setup Diagram

#### SoC Mode : 

![Figure: Setup Diagram SoC Mode for BLE AE Central Example](resources/readme/blecentral_soc_ncp.png)

## Steps to Run Demo

### Getting Started

#### Instructions for Simplicity Studio IDE and Silicon Labs devices (SoC and NCP Modes)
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
  - **Note:** To compile Keil examples, download the Gecko SDK and place WiSeConnect under its `extension` folder as `gecko-sdk/extension/wiseconnect` (directory junction/symlink is fine). Open the `.uvprojx` from that path only.
  - Open the BLE AE Central µVision project - **siwx91x_bluetooth_le_ae_central_freertos.uvprojx** by navigating to **Gecko SDK → extension → wiseconnect → examples → snippets → ble → siwx91x_bluetooth_le_ae_central_freertos → keil_project**.

### Configuration and Setup

The application can be configured to suit your requirements and development environment. Read through the following sections and make any changes needed.

- In the Project Explorer pane of the IDE, expand the project created from your selected `.slcp` (for example, **siwx91x_bluetooth_le_soc_ae_central_freertos**, **siwx91x_bluetooth_le_host_ae_central_freertos_spi**, or **siwx91x_bluetooth_le_host_ae_central_freertos_uart**) and open the **app.c** file. Configure the following parameters based on your requirements.    
   - **Remote device configuration parameters**
   
      - `RSI_BLE_DEV_ADDR_TYPE` refers to the address type of the remote device to connect.
         - Based on address type of remote device, valid configurations are `LE_RANDOM_ADDRESS` and `LE_PUBLIC_ADDRESS`
         ```c
         #define RSI_BLE_DEV_ADDR_TYPE                          LE_PUBLIC_ADDRESS 
         ```
      
      - `RSI_BLE_DEV_ADDR` refers to the address of the remote device to connect.
         ```c
         #define RSI_BLE_DEV_ADDR                               "00:1E:7C:25:E9:4D" 
         ```
      - `RSI_REMOTE_DEVICE_NAME` refers to the name of remote device to which Silicon Labs device has to connect.
         ```c
         #define RSI_REMOTE_DEVICE_NAME                         "SILABS_DEV" 
         ```
         > **Note:** You're required to configure either the `RSI_BLE_DEV_ADDR` or `RSI_REMOTE_DEVICE_NAME` of the remote device.
   - **Power Save Configuration**
      - Configure `ENABLE_NWP_POWER_SAVE` parameter to enable power save mode.      
         ```c
         #define ENABLE_NWP_POWER_SAVE              1
         ```
      > **Note:** If you are using the NCP-EXP-Board, refer the "**Powersave functionality with NCP expansion board**" section  the ***Getting started with SiWx91x NCP*** guide.

   >**Note:** `app.c` files are already set with desired configuration in respective example folders user need not change for each example. 

- Change the following parameters as desired in **ble_config.h**
    - `Initiating phys:` 
    ```c
        #define INITIATING_PHYS (PHY_1M | PHY_2M | PHY_LE_CODED)
    ```
    - `LE_SCAN_INTERVAL` refers to primary phy scan interval.
    - `LE_SCAN_WINDOW` refers to primary phy scan window.
    - `SEC_PHY_LE_SCAN_INTERVAL` refers to secondary phy scan interval.
    - `SEC_PHY_LE_SCAN_WINDOW` refers to secondary phy scan window.
   ```c
       #define LE_SCAN_INTERVAL         0x100
       #define LE_SCAN_WINDOW           0x50
       #define SEC_PHY_LE_SCAN_INTERVAL 0x100
       #define SEC_PHY_LE_SCAN_WINDOW   0x50
   ```
   >**Note:** Scan window value should always be less than or equal to scan inerval.

    - `RSI_BLE_SCAN_TYPE` refers to primary phy scan type.
    - `SEC_PHY_BLE_SCAN_TYPE` refers to secondary phy scan type.  
    - `RSI_BLE_SCAN_FILTER_TYPE` refers to the scan filter type

   ```c
       #define RSI_BLE_SCAN_TYPE        SCAN_TYPE_ACTIVE
       #define SEC_PHY_BLE_SCAN_TYPE    SCAN_TYPE_ACTIVE
       #define RSI_BLE_SCAN_FILTER_TYPE SCAN_FILTER_TYPE_ALL
   ```
    - `BLE_SCAN_DUR` refers to extended scan duration.
    - `BLE_SCAN_PERIOD` refers to extended scan period. 
    - `BLE_SCAN_ENABLE_FILTER_DUP` refers to enable scan filter duplicates. 

   ```c
       #define BLE_SCAN_ENABLE_FILTER_DUP 0x00 
       #define BLE_SCAN_DUR               0x00
       #define BLE_SCAN_PERIOD            0x00
   ```
    - `RSI_SEL_INTERNAL_ANTENNA` refers to select internal antenna.
    - `RSI_SEL_EXTERNAL_ANTENNA` refers to select aftermarket antenna. 
   ```c
       #define RSI_SEL_INTERNAL_ANTENNA 0x00
       #define RSI_SEL_EXTERNAL_ANTENNA 0x01
   ```   
>**Note:** `ble_config.h` files are already set with desired configuration in respective example folders user need not change for each example.

- The desired scan parameters are provided for AE_SCAN_SET1. you can enable similar parameters for AE_SCAN_SET2
```c
	ae_set_scan_params.own_addr_type               			 	= LE_PUBLIC_ADDRESS; // SiWx917 device address type
	ae_set_scan_params.scanning_filter_policy       			= RSI_BLE_SCAN_FILTER_TYPE; //filter policy to be used.
	ae_set_scan_params.scanning_phys                			= (PHY_1M | PHY_LE_CODED);
    ae_set_scan_params.ScanParams[AE_SCAN_SET1].ScanType        = RSI_BLE_SCAN_TYPE;
	ae_set_scan_params.ScanParams[AE_SCAN_SET1].ScanInterval 	= LE_SCAN_INTERVAL;
	ae_set_scan_params.ScanParams[AE_SCAN_SET1].ScanWindow   	= LE_SCAN_WINDOW;
```

- SET2_ENABLE is a configuration parameter that enables or disables  AE_SCAN_SET2 functionality.
```c
	#define SET2_ENABLE 1
```
- Parameters to Configure scan enable
```c
	ae_set_scan_enable.enable                       = RSI_BLE_START_SCAN;
	ae_set_scan_enable.filter_duplicates            = BLE_SCAN_ENABLE_FILTER_DUP;
	ae_set_scan_enable.duration                     = BLE_SCAN_DUR;
	ae_set_scan_enable.period                       = BLE_SCAN_PERIOD;
```

> **Note**: For recommended settings, please refer the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

### Steps for Execution

#### Instructions for Simplicity Studio IDE and Silicon Labs devices (SoC and NCP Modes)
Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application
- Flash, run and debug the application

#### Instructions for Keil IDE and STM32F411RE MCU

- Build the application.
- Set the Docklight up by connecting STM32's Serial COM port. This enables you to view the application prints.
- Flash, run and debug the application.

Follow the steps as mentioned for the successful execution of the application:

1. Configure the remote BLE device in peripheral mode, add the complete local name record, enable the scan response data, and connectable options to the advertising data. And keep it in the advertising mode. Ensure that the specified remote device name in the RSI_REMOTE_DEVICE_NAME macro is proper.

   ![](resources/readme/centraladvertiser.png)

   > **Note:** 
   > - Refer the [Creating New Advertisement Sets](https://docs.silabs.com/bluetooth/5.0/miscellaneous/mobile/efr-connect-mobile-app) for configuring the Simplicity Connect mobile App(formerly EFR Connect App) as advertiser. 
   > - The provided mobile screenshots are from the 2.8.1 version of the Simplicity Connect App(formerly EFR Connect App), it is recommended to use the latest version. 
2. After the program gets executed, Silicon Labs device tries to connect with the remote device specified in `RSI_BLE_DEV_ADDR` or `RSI_REMOTE_DEVICE_NAME` macro.
3. Observe that the connection is established between the desired device and SiWx91x module. 

  ![](resources/readme/deviceconnected.png) 
   > **Note:** Examples for BLE peripherals: Bluetooth dongle, mobile application, TA sensor tag.

4. Refer the following images for console prints.

   ![Application Prints Soc](resources/readme/ae_central_logs.png)

## Troubleshooting

If you encounter issues while running the BLE AE Central example, check the following:

- Ensure the correct radio board is connected and the connectivity firmware is up to date.
- Verify that `RSI_BLE_DEV_ADDR_TYPE`, `RSI_BLE_DEV_ADDR`, and `RSI_REMOTE_DEVICE_NAME` match the target peripheral.
- If the device is not scanned, confirm `INITIATING_PHYS` includes the PHY the peripheral is advertising on (1M / 2M / Coded).
- Make sure `LE_SCAN_WINDOW` is less than or equal to `LE_SCAN_INTERVAL` for both primary and secondary PHY.
- If `SET2_ENABLE` is used, verify scan parameters are configured for `AE_SCAN_SET2` as well.
- For NCP mode, confirm the SPI/UART wiring between the host MCU and the SiWx91x NCP is correct.

## Resources

- [WiSeConnect Getting Started Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [WiSeConnect API Reference Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-api-reference-guide-si91x-driver/)
- [Simplicity Connect Mobile App](https://www.silabs.com/developers/simplicity-connect-mobile-app)

## Report Bugs and Get Support

Report issues and get help from the Silicon Labs community:

- [Silicon Labs Community](https://www.silabs.com/community)

## Limitations for this App

 - The SL logging framework is not supported for AE feature