# Wi-Fi - Azure IoT MQTT Client Application

## High-Level Overview

Demonstrates how to connect a device to Azure IoT Hub using Wi-Fi.

## Table of Contents

- [Wi-Fi - Azure IoT MQTT Client Application](#wi-fi---azure-iot-mqtt-client-application)
  - [High-Level Overview](#high-level-overview)
  - [Table of Contents](#table-of-contents)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [Setup Diagram](#setup-diagram)
  - [Getting Started](#getting-started)
  - [Setup from Empty Project](#setup-from-empty-project)
  - [Application Build Environment](#application-build-environment)
  - [Test the Application](#test-the-application)
    - [Using Simplicity Studio Energy Profiler for Current Measurement](#using-simplicity-studio-energy-profiler-for-current-measurement)
    - [Follow the steps below for successful execution of the application:](#follow-the-steps-below-for-successful-execution-of-the-application)
  - [**Appendix**](#appendix)
    - [1.1 ***Azure Account Creation***](#11-azure-account-creation)
    - [1.2 ***Azure IoT Hub and Device Creation***](#12-azure-iot-hub-and-device-creation)
    - [1.3 **Register the Authentication Method**](#13-register-the-authentication-method)
    - [1.3.1 ***Register IoT Device with Symmetric Key Authentication in IoT Hub:***](#131-register-iot-device-with-symmetric-key-authentication-in-iot-hub)
    - [1.3.2 ***Register IoT Device with X.509 Authenticated Device with IoT Hub***](#132-register-iot-device-with-x509-authenticated-device-with-iot-hub)
  - [Documentation](#documentation)
  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs and Get Support](#report-bugs-and-get-support)
## Purpose/Scope

This application demonstrates how to configure the SiWx91x module as an Azure device endpoint. It also explains how to establish a connection with the Azure IoT Hub, send telemetry messages to Hub from the device (D2C), and receive the messages from the IoT Hub (C2D).

## Prerequisites/Setup Requirements

> **NOTE:** The application uses SNTP to obtain Unix time required for SAS token generation. SAS token generation requires access to the NTP server `0.pool.ntp.org` before the device can connect to Azure IoT Hub over MQTT.

### Hardware Requirements  

- A Windows PC
- A Wireless Access Point
- **SoC Mode**:
  - Standalone
    - BRD4002B Wireless Pro Kit Mainboard [SI-MB4002B](https://www.silabs.com/development-tools/wireless/wireless-pro-kit-mainboard?tab=overview)
    - Radio Boards
  	  - BRD4338A [SiWx917-RB4338A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4338a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)
  	  - BRD4342A [SiWx917-RB4342A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx91x-rb4342a-wifi-6-bluetooth-le-soc-radio-board?tab=overview)
  	  - BRD4339B [SiWx917-RB4339B](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-at)
  	  - BRD4340A [SiWx917-RB4340A](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/getting-started-with-at)
  	  - BRD4343A [SiWx917-RB4343A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343a-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)
  	  - BRD4343C [SiWx917-RB4343C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4343c-wi-fi-6-bluetooth-le-8mb-flash-radio-board-for-module?tab=overview)
  - Kits
	- SiWG917 Dev Kit [BRD2605B]
  	- SiWx917 Pro Kit [Si917-PK6031A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-pro-kit?tab=overview)
  	- SiWx917 Pro Kit [Si917-PK6032A]
    - SiWx917 AC1 Module Explorer Kit [BRD2708A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-ek2708a-explorer-kit?tab=overview)
  - For Soc Mode, the Simplicity Studio Energy Profiler can be used for the current consumption measurement - [Simplicity Studio Energy Profiler](#using-simplicity-studio-energy-profiler-for-current-measurement).
  - USB to UART converter
- **NCP Mode** (select either the EFR32 or STM32 host MCU platform; a single platform is sufficient to run the application):
  - **Option 1: EFR32 host**
    - Standalone
      - BRD4002B Wireless Pro Kit Mainboard [SI-MB4002B](https://www.silabs.com/development-tools/wireless/wireless-pro-kit-mainboard?tab=overview)
      - EFR32xG24 Wireless 2.4 GHz +10 dBm Radio Board [xG24-RB4186C](https://www.silabs.com/development-tools/wireless/xg24-rb4186c-efr32xg24-wireless-gecko-radio-board?tab=overview)
      - NCP Expansion Kit with NCP Radio Boards
        - [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
        - [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
        - [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045A](https://www.silabs.com/development-tools/wireless/wi-fi/expansion-adapter-board-for-co-processor-radio-boards?tab=overview)
    - Kits
    	- EFR32xG24 Pro Kit +10 dBm [xG24-PK6009A](https://www.silabs.com/development-tools/wireless/efr32xg24-pro-kit-10-dbm?tab=overview)

  - **Option 2: STM32F411RE host**
    - [STM32F411RE](https://www.st.com/en/microcontrollers-microprocessors/stm32f411re.html) MCU
    - NCP Expansion Kit with NCP Radio Boards
      - [BRD4346A](https://www.silabs.com/development-tools/wireless/wi-fi/siwx917-rb4346a-wifi-6-bluetooth-le-soc-4mb-flash-radio-board?tab=overview) + [BRD8045C](https://www.silabs.com/development-tools/wireless/wi-fi/shield-adapter-board-for-co-processor-radio-boards?tab=overview)
      - [BRD4357A](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357a-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045C](https://www.silabs.com/development-tools/wireless/wi-fi/shield-adapter-board-for-co-processor-radio-boards?tab=overview)
      - [BRD4357C](https://www.silabs.com/development-tools/wireless/wi-fi/siw917y-rb4357c-wi-fi-6-bluetooth-le-4mb-flash-radio-board-for-rcp-and-ncp-modules?tab=overview) + [BRD8045C](https://www.silabs.com/development-tools/wireless/wi-fi/shield-adapter-board-for-co-processor-radio-boards?tab=overview)

  - Interface and host MCU supported
    - SPI : EFR32 and STM32
    - UART : EFR32

### Software Requirements

- Simplicity Studio
- [Keil IDE](https://www.keil.com/) (to be used with STM32F411RE MCU)
  - Download the [Simplicity Studio IDE](https://www.silabs.com/developers/simplicity-studio).
  - Follow the [Simplicity Studio user guide](https://docs.silabs.com/simplicity-studio-5-users-guide/1.1.0/ss-5-users-guide-getting-started/install-ss-5-and-software#install-ssv5) to install Simplicity Studio IDE.

### Project Files

| Project | File |
|---|---|
| Wi-Fi - Host Azure IoT FreeRTOS (SPI) | `wifi_host_azure_iot_freertos_spi.slcp` |
| Wi-Fi - SoC Azure IoT FreeRTOS (PSRAM) | `wifi_soc_azure_iot_freertos_psram.slcp` |
| Wi-Fi - SoC Azure IoT FreeRTOS | `wifi_soc_azure_iot_freertos.slcp` |

### Setup Diagram

- **SoC:**

  ![Figure: Setup Diagram SoC Mode for Azure MQTT Subscribe-Publish Example](resources/readme/azuresetupsoc.png)

- **NCP:**

  ![Figure: Setup Diagram NCP Mode for Azure MQTT Subscribe-Publish Example](resources/readme/azuresetupncp.png)

>**NOTE:**
>
>- The Host MCU platform (EFR32MG21) and the SiWx91x interact with each other through the SPI interface.

## Getting Started

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

For details on the project folder structure, see the [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure) page.

## Setup from Empty Project

Use this section when building the application from a minimal/empty template so you can see which software components and configurations the feature needs. Creating the example from **Example Projects & Demos** installs these automatically.

The component and configuration list below is for the SoC project.

1. In Simplicity Studio, create a **SiWx91x Platform - Empty C FreeRTOS** project for your board (or another minimal Wi-Fi SoC empty template if available).
2. Open the project `.slcp` file, select the **Software Components** tab, and install the components below (search by label or component ID).
3. Apply the listed configurations and preprocessor defines.
4. Copy this example's application sources into the project (replace the empty-project sources):
   - `app.c`
   - `app.h`
   - `demo_config.h`
   - `transport_tls_socket.h`
5. Configure credentials and application parameters as described in [Application Build Environment](#application-build-environment).
6. Build, flash, and run.

### Core / RTOS

- **sl_main (System Init)** (`sl_main`)
- **FreeRTOS** (`freertos`)
- **FreeRTOS Heap 3** (`freertos_heap_3`)
- **Memory Manager** (`memory_manager`)
- **System Calls** (`syscalls`)
- **Default RAM Memory Configuration** (`si91x_memory_default_config`)

### Wi-Fi / networking

- **WiSeConnect Common Library** (`wiseconnect_common`)
- **Wi-Fi** (`wifi`)
- **Offload Network Stack** (`sl_si91x_internal_stack`)
- **WiSeConnect Resources** (`wifi_resources`)
- **HMAC** (`sl_si91x_hmac`)
- **Crypto - Common** (`sl_si91x_crypto`)
- **WRAP** (`sl_si91x_wrap`)
- **Network Manager** (`network_manager`)
- **Basic Network Configuration Manager** (`basic_network_config_manager`)
- **SiWx91x Asynchronous Socket** (`sl_si91x_asynchronous_socket`)
- **Azure FreeRTOS Middleware** (`azure_freertos_middleware`)
- **SNTP Client** (`sntp`)

### Power / wakeup

- **Power Manager** (`sl_power_manager`)

### Console / logging

- **Log - None** (`log_none`)
- **SL Log Core** (`si91x_log`)
- **Log Backend I/O Stream - Formatted Output** (`si91x_log_iostream_formatted`)
- **IO Stream** (`iostream_si91x`)
- **IO Stream Retarget STDIO** (`iostream_retarget_stdio`)
- **IO Stream UART (SiWx91x)** (`iostream_uart_si91x`), instance: `vcom`

### Required configurations

In the `.slcp` **Configuration** view (and Board Control / wakeup components where applicable), set:

- `SL_LOG_CONFIG_LEVEL_COMPILE_TIME` = `SL_LOG_CONFIG_LEVEL_INFO`
- `SL_BOARD_ENABLE_VCOM` = `1`
- `configTICK_RATE_HZ` = `1000`

### Preprocessor defines

In the `.slcp` **Defines**, add:

- `SLI_SI91X_INTERNAL_SNTP_CLIENT`
- `azureiotconfigKEEP_ALIVE_TIMEOUT_SECONDS` = `600`

### Feature-specific notes

- Application connects to azure cloud.

> **Tip**: Prefer creating the sample from Example Projects when you only need to run the demo. Use this empty-project path when integrating the feature into your own application.
## Application Build Environment

The application can be configured to suit user requirements and development environment. Read through the following sections and make any changes needed.

In the Project explorer pane, expand the **config** folder and open the ``sl_net_default_values.h`` file. Configure the following parameters to enable your Silicon Labs Wi-Fi device to connect to your Wi-Fi network.

- STA instance related parameters

	- DEFAULT_WIFI_CLIENT_PROFILE_SSID refers to the name with which the Wi-Fi network shall be advertised. The SiWx91x module is connected to it.
	
	```c
  	#define DEFAULT_WIFI_CLIENT_PROFILE_SSID               "YOUR_AP_SSID"      
  	```

	- DEFAULT_WIFI_CLIENT_CREDENTIAL refers to the secret key if the access point is configured in WPA-PSK/WPA2-PSK security modes.

  	```c 
  	#define DEFAULT_WIFI_CLIENT_CREDENTIAL                 "YOUR_AP_PASSPHRASE" 
  	```
  
	- DEFAULT_WIFI_CLIENT_SECURITY_TYPE refers to the security type if the access point is configured in WPA/WPA2 or mixed security modes.
  	```c
  	#define DEFAULT_WIFI_CLIENT_SECURITY_TYPE              SL_WIFI_WPA2 
  	```
  
- Other STA instance configurations can be modified if required in `default_wifi_client_profile` configuration structure.

Open the ``demo_config.h`` file. Configure the following parameters.
- Refer to connection string from [Appendix](#appendix) 1.3.1 step 5 to define the following macros:
  - IoTHub hostname
  	```c
  	#define democonfigHOSTNAME              YOUR IOT HUB HOSTNAME HERE 
  	```

  - IoTHub device Id
  	```c
  	#define democonfigDEVICE_ID              YOUR DEVICE ID HERE
  	```
  > **Note**
  - To use Symmetric Key
    ```c
      #define USE_SYMMETRIC_KEY   1 
    ```
  - To use x509 Key
    ```c
      #define USE_SYMMETRIC_KEY   0 
    ```
  > **Note** : By default, Symmetric Key is set.
  - Device symmetric key
  	```c
  	#define democonfigDEVICE_SYMMETRIC_KEY              Symmetric key
  	```

  - Client's X509 Certificate
  	```c
  	#define democonfigCLIENT_CERTIFICATE_PEM            YOUR DEVICE CERT HERE
  	```

  - Client's private key
  	```c
  	#define democonfigCLIENT_PRIVATE_KEY_PEM            YOUR DEVICE PRIVATE KEY HERE
  	```

- Loading the certificates

  - If SAS authentication is to be used, only the CA ceritificate has to be loaded into the SiWx91x module. The CA certificate is already provided in the SDK in the linear array format (`silabs_dgcert_ca.pem.h`) and no additional configurations are required regarding the certificates.

    ```c
    // Certificate includes
    #include "silabs_dgcert_ca.pem.h"
    ```

  - If X509 authentication is to be used, three certificates (CA certificate, device certificate, and the private key certificate) are required for the authentication process and these certificates have to be loaded into the SiWx91x module. The CA certificate is provided in the SDK, but the device certificate and the private key certificates have to be generated, converted to linear array format, and loaded into the module. Refer to [Register IoT Deivice with X.509 Authenticated Device with IoT Hub](#132---register-iot-deivice-with-x509-authenticated-device-with-iot-hub) regarding the process of generating the certificates, converting the certificates to linear array format, and loading into the module.

    ```c
    // Certificate includes
    #include "silabs_client_cert.pem.h"
    #include "silabs_client_key.pem.h"
    #include "silabs_dgcert_ca.pem.h"
    ```

  > **Note** : This application continuously receives and sends publish messages between the cloud and the IoT Hub.

  > **Note** :
 The included Cloud connectivity certificates are for reference only. If using default certificates in the release, cloud connection will not work. You must replace the default certificates with valid certificates while connecting to the appropriate Cloud/OpenSSL Server.

> **Note**: For recommended settings, please refer the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

## Test the Application

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application.
- Flash, run, and debug the application.

- SoC and NCP mode

   ![Application prints](resources/readme/application_prints_soc1.png)

   ![Application prints](resources/readme/application_prints_soc2.png)

### Using Simplicity Studio Energy Profiler for Current Measurement

- After the application code is flashed onto the module, the energy profiler can be used to measure current consumption.

- From Tools, choose **Energy Profiler** and click **OK**.

    ![Figure: Energy Profiler Step 6](resources/readme/energy_profiler_step_1.png)

- From Quick Access, choose **Start Energy Capture** option.

    ![Figure: Energy Profiler Step 7](resources/readme/energy_profiler_step_2.png)

    > **Note** The target part and board name have to be reverted to default to flash application binary.

  ![Figure: Energy Profiler Step 8](resources/readme/energy_profiler_step_3.png)
- The following example shows the average current consumption measured in the power meter.

    ![output_prints](resources/readme/power_meter_avg_current_consumption.png)

###  Follow the steps below for successful execution of the application:

1. The SiWx917 configured as Wi-Fi station connects to the access point with Internet connection in OPEN/WPA-PSK/WPA2-PSK mode.
2. Required certificates are loaded, and SiWx917 tries to connect to the Azure IoT hub device using the credentials configured in the application.
3. The SiWx917, upon connection, sends five telemetry messages to Azure Hub and waits to receive at least five C2D messages.
4. Refer to Appendix section [Steps to check Telemetry message on Azure cloud](#appendix-2--steps-to-check-telemetry-message-on-azure-cloud) to check the messages sent by the application to the cloud in the Azure portal.
5. Refer to Appendix section [Steps to send c2d message from the cloud](#appendix-3--steps-to-send-c2d-message-from-the-cloud) for information on how to send C2D messages from the Azure Hub.

## **Appendix**

***Appendix-1*** : **Azure Account Creation and IoT Device Registration**

### 1.1 ***Azure Account Creation***

- Azure offers a free 30-day trail account for all new account holders. Depending on the services you receive, later you will be charged in [Pay-as-you-go way.](https://azure.microsoft.com/en-in/pricing/)

- You can follow the steps below or refer to [how to create an Azure Account.](https://docs.microsoft.com/en-us/learn/modules/create-an-azure-account/)

**Step 1:** Navigate to <https://azure.microsoft.com/>.

**Step 2:** Click on “Free Account” in the top right.

![Azure account ](resources/readme/azureaccountcreatea.png)

  **Step 3:** Confirm that you wish to "Start for free".

![Azure free trial](resources/readme/azureaccountcreateb.png)

  **Step 4:** Enter the details requested to register your Microsoft Azure account (details like email, username, password, etc.).

  **Step 5:** Finally, agree to the Microsoft Azure terms and conditions to complete the setup process.

![Azure account complete](resources/readme/azureaccountcreatec.png)

  **Step 6:** At this stage you should be getting an Azure link for your Azure Account.

You have now successfully created your Azure account and you will be able to access all Azure Services.

### 1.2 ***Azure IoT Hub and Device Creation***

- Follow the steps below or refer to [how to create an IoT Hub](https://docs.microsoft.com/en-us/azure/iot-hub/).
- Azure IoT Hub acts as a gateway between IoT devices and Azure Cloud Services.
- Let's create a new IoT Hub service by logging in to your Azure account at <https://portal.azure.com/#home>.

  ![Azure login](resources/readme/azureaccountlogin.png)

  **Step 1:** Click on the “Create a resource icon”.

  ![Create Resource](resources/readme/azureresourcecreatea.png)

  **Step 2:** Search for “IoT Hub” in the marketplace.

  ![Iot hub Search](resources/readme/azureresourcecreateb.png)

  **Step 3:** This will open the page shown below. Select IoT Hub under “Create”.

  ![Create IoT Hub](resources/readme/azureiothubcreate.png)

  **Step 4:** Update the Basics details with the information below.

  **Step 5:** If a resource group is already available, choose the available resource group in the Resource group drop-down. If it is not available, then create a resource group as shown in the image and click "Next: Networking".

  ![Create IoT Hub Step1](resources/readme/azurecreateresourcegroupiothub.png)

  ![Create IoT Hub Step2](resources/readme/azurecreateiothub1.png)

  **Step 6:** Configure the following parameters (default settings) and click "Next : Management".

  ![Create IoT Hub Step3](resources/readme/azurecreateiothub2.png)

  **Step 7:** Configure the following parameters (default settings) and click "Next : Add-ons".
  
  ![Create IoT Hub Step4](resources/readme/azurecreateiothub3.png)

  **Step 8:** Configure the following parameters (default settings) and click "Next : Tags".

  ![Create IoT Hub Step5](resources/readme/azurecreateiothub4.png)

  **Step 9:** Configure the following parameters (default settings) and click "Next : Review + create".

  ![Create IoT Hub Step6](resources/readme/azurecreateiothub5.png)

  **Step 10:** Create the IoT Hub by clicking on "Create".

  ![Create IoT Hub Step7](resources/readme/azurecreateiothub6.png)

  **Step 11:** This should create your IoT Hub.

  ![IoT Hub resource](resources/readme/azurecreateiothub7.png)

We now have an IoT Hub ready and can proceed with creating a device identity in the identity registry. A device cannot connect to a hub unless it has an entry in the identity registry.

  **Step 1:**  Navigate to your IoT Hub resource.

  ![IoT Hub resource](resources/readme/azurehomepageiothub.png)
  
  **Step 2:** Navigate to Device management > Devices and choose "Add Device" option.

  ![Select IoT Device](resources/readme/azureiothubadddevice.png)

  To enable the device interactions after SAS authentication, refer to the [Register IoT Device with symmetric key authentication in IoT Hub](#131---register-iot-device-with-symmetric-key-authentication-in-iot-hub) section.
  
  To enable the device interactions after X509 self-signed certificate authentication, refer to the [Register IoT Deivice with X.509 Authenticated Device with IoT Hub](#132---register-iot-deivice-with-x509-authenticated-device-with-iot-hub) section.

### 1.3 **Register the Authentication Method**

### 1.3.1 ***Register IoT Device with Symmetric Key Authentication in IoT Hub:***

  **Step 1:** In **Create a device**, provide a name for your new device and select authentication type as "Symmetric key" and Save. This action creates a device identity for your IoT hub.

  ![Create Device](resources/readme/azurecreatedevicea.png)

  **Step 2:** After the device is created, open the device from the list in the **IoT devices** pane. Select the device created  and copy the **Primary Connection String** for use later.

  ![Create Device](resources/readme/azurecreatedevicea2.png)

  ![Primary connection string](resources/readme/azurecopyconnstring.png)

  **Step 3:** For symmetric key authentication, the primary connection string has to be referred.
 For example, consider the below sample connection string
 HostName=example.azure-devices.net;DeviceId=example_Device_SymKey;SharedAccessKey=xxxxxx";
 then configure macros as below:
 ```c
#define democonfigHOSTNAME "example.azure-devices.net"
#define democonfigDEVICE_ID "example_Device_SymKey"
#define democonfigDEVICE_SYMMETRIC_KEY "xxxxxx"
 ```
The device is now successfully registered to IoT Hub with Symmetric key authentication type.

### 1.3.2 ***Register IoT Device with X.509 Authenticated Device with IoT Hub***

 For X.509 self-signed authentication, sometimes referred to as thumbprint authentication, you need to create certificates to place on your device. These certificates have a thumbprint in them that you share with IoT Hub for authentication.

 Follow the steps below or refer to the [Register a X.509 Device](https://docs.microsoft.com/en-us/azure/iot-edge/how-to-authenticate-downstream-device?view=iotedge-2021-11#x509-self-signed-authentication).

  **Step 1:** Generating X509 Self-signed certificates

  Generate the IoT device's x509 Certificate and the Private key certificate by using the following OpenSSL command from a Powershell window:

  `Openssl req -newkey rsa:2048 -nodes -keyout azure_client_key.pem -x509 -days 365 -out azure_client_cert.pem`

  After executing the above command, the user is prompted to enter details such as Country Name. Click enter for all the fields.

 ![x509 certificate generation with OpenSSL](resources/readme/azureclientx509openssl.png)

  The following private key and device certificate files are generated:

- `azure_client_key.pem`  is the private key file
- `azure_client_cert.pem` is the x509 device certificate file

 **Step 2:** Capture the x509 certificate's Fingerprint (either SHA1 or SHA256)

  command for SHA-1 : ```openssl x509 -in azure_client_cert.pem -fingerprint -noout```

  Command for SHA-256 : ```openssl x509 -in azure_client_cert.pem -fingerprint -noout -sha256```

  ![x509 fingerprint](resources/readme/azureclientx509fingerprint.png)

   Copy the fingerprint hexadecimal number with 40 length [considering SHA1 type] and remove the **':'** from the fingerprint. The end result should look as follows:

  `E2927BCA4BEBB41DE54DCCDE3148AE6AD8D175C8`

  **Step 3:** Go to Azure Portal - IoTHub to create a new device with authentication type as X.509 Self-signed

  Fill the Device ID field. Choose X.509 Self-signed as Authentication type. Enter the copied fingerprints into both Primary Thumprint and Secondary Thumbprint fields.
  Click Save.

  ![Create x509 Device](resources/readme/azurex509devicecreate.png)

  **Step 4:** Converting the certificates to linear array format
  
  Copy the generated certificate file (azure_client_cert.pem) and key file (azure_client_cert.pem) into the <SDK_path>/resources/certificates.

  Copy the certificate_to_array.py script from <SDK_path>/resources/scripts to <SDK_path>/resources/certificates.

  Execute the following python commands to convert the generated certificate and key files into linear array format:

  ```sh
  python certificate_to_array.py azure_client_cert.pem

  python certificate_to_array.py azure_client_key.pem
  ```

  The files "azure_client_cert.pem.h" and "azure_client_key.pem.h" are overwritten with the contents of the certificate and keyfiles which we have generated earlier.

  **Step 5:** For X.509 self-signed authentication, there is no connection string available. We can configure as below:
  ```c
  #define democonfigHOSTNAME "example.azure-devices.net"
  #define democonfigDEVICE_ID "example_Device_x509_Key"
   ```
   The device is now successfully registered with the IoT Hub with X509 self signed authentication type.

***Appendix-2*** : **Steps to Check Telemetry Message on Azure Cloud**

  **Step 1:** Login to Azure portal.

  ![Azure portal login](resources/readme/azureportalloginsend.png)

  **Step 2:** Click on Cloud shell in the portal.

  ![Cloud shell](resources/readme/azurecloudshellsend.png)

  **Step 3:** To check the telemetry message sent from application, execute the below command in the shell:

  az iot hub monitor-events --hub-name <iot_hub_name> --output table

  eg: az iot hub monitor-events --hub-name azure-iothub-1 --output table

  **Step 4:** The received telemetry message will be displayed as follows:
  
  ![Azure telemetry messages](resources/readme/azureviewmsg.png)

***Appendix-3*** : **Steps to Send c2d Message from the Cloud**

  **Step 1:** az iot hub monitor-events --hub-name <hub_name> --output table

  **Step 2:** Login to Azure portal and navigate to the Hub that the device is created in.

  ![Azure portal login](resources/readme/azurehubopen.png)

  **Step 3:** Click on Cloud shell in the portal.

  ![Cloud shell](resources/readme/azurecloudshell.png)

  **Step 4:** To send C2D message from the cloud, execute the following command in the azure cli:

  az iot device c2d-message send -d {YourDeviceName} -n {YourIoTHubName} --data "data sent from cloud"

  eg: az iot device c2d-message send -d device-1 -n azure-iothub-1 --data "data sent from cloud"

  ![C2D messages](resources/readme/azurecloudshellsendcmd.png)

  **Step 5:** The device upon receiving the messages will display on the terminal.

  ![C2D messages](resources/readme/azuremsgfromcloudprints.png)


   ## Documentation 

- Azure middleware : [Azure middleware document](https://azure.github.io/azure-iot-middleware-freertos/)

- Core MQTT: [Core MQTT document](https://freertos.github.io/coreMQTT-Agent/main/) 

## Troubleshooting

If you encounter issues while running the Azure IoT MQTT Client example, check the following:

- Verify that `DEFAULT_WIFI_CLIENT_PROFILE_SSID`, `DEFAULT_WIFI_CLIENT_CREDENTIAL`, and `DEFAULT_WIFI_CLIENT_SECURITY_TYPE` in `sl_net_default_values.h` match your access point settings and that the AP has internet access.
- Confirm that the device can reach the NTP server `0.pool.ntp.org`. SAS token generation requires a successful SNTP time sync before the device can connect to Azure IoT Hub over MQTT.
- Confirm that `democonfigHOSTNAME`, `democonfigDEVICE_ID`, and authentication credentials in `demo_config.h` match your Azure IoT Hub and registered device settings.
- For symmetric key authentication, set `USE_SYMMETRIC_KEY` to `1` and configure `democonfigDEVICE_SYMMETRIC_KEY` from the IoT Hub primary connection string as described in [Register IoT Device with Symmetric Key Authentication in IoT Hub](#131-register-iot-device-with-symmetric-key-authentication-in-iot-hub).
- For X.509 authentication, set `USE_SYMMETRIC_KEY` to `0`, generate and convert device certificates using `certificate_to_array.py`, and include the generated `.h` files as described in [Register IoT Device with X.509 Authenticated Device with IoT Hub](#132-register-iot-device-with-x509-authenticated-device-with-iot-hub).
- Replace the default cloud connectivity certificates in the WiseConnect SDK with valid certificates. The included certificates are for reference only.
- If telemetry or C2D messages are not visible, verify that the device connected to IoT Hub successfully and use the Azure CLI commands in [Appendix-2](#appendix-2--steps-to-check-telemetry-message-on-azure-cloud) and [Appendix-3](#appendix-3--steps-to-send-c2d-message-from-the-cloud).
- When you use Energy Profiler, revert the target part and board name to the defaults before you flash the application binary.

## Resources

- [WiSeConnect Getting Started Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [Azure IoT Middleware for FreeRTOS](https://azure.github.io/azure-iot-middleware-freertos/)
- [Azure IoT Hub Documentation](https://docs.microsoft.com/en-us/azure/iot-hub/)
- [WiSeConnect Recommended Settings Guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/)

## Report Bugs and Get Support

You are always encouraged and welcome to report any issues you found to us via [Silicon Labs Community](https://www.silabs.com/community).
