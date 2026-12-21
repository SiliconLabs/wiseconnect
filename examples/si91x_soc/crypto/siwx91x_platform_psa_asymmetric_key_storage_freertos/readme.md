# SiWx91x Platform - PSA Asymmetric Key Storage FreeRTOS

## Table of Contents

- [SiWx91x Platform - PSA Asymmetric Key Storage FreeRTOS](#siwx91x-platform---psa-asymmetric-key-storage-freertos)
  - [Table of Contents](#table-of-contents)
  - [Purpose/Scope](#purposescope)
  - [Prerequisites/Setup Requirements](#prerequisitessetup-requirements)
    - [Hardware Requirements](#hardware-requirements)
    - [Software Requirements](#software-requirements)
    - [Setup Diagram](#setup-diagram)
  - [Getting Started](#getting-started)
  - [Application Build Environment](#application-build-environment)
    - [Application Configuration Parameters](#application-configuration-parameters)
  - [Test the Application](#test-the-application)
    - [Expected Output](#expected-output)
  - [Troubleshooting](#troubleshooting)
  - [Resources](#resources)
  - [Report Bugs/Support](#report-bugssupport)

## Purpose/Scope

- This application contains example code that demonstrates the Platform Security Architecture (PSA) asymmetric key storage functionality.
- This application uses the hardware accelerator for key generation using an Elliptic Curve Cryptography (ECC) curve and Elliptic Curve Diffie-Hellman (ECDH) calculation.

## Prerequisites/Setup Requirements

Before you run the application, you need the following to set it up.

### Hardware Requirements

  - Windows PC
  - Silicon Labs SiWx91x Evaluation Kit [WPK (BRD4002) + BRD4338A]

### Software Requirements

- Simplicity Studio

### Setup Diagram

 ![Figure: Introduction](resources/readme/image508a.png)

## Getting Started

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project ](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

For details on the project folder structure, see the [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure) page.

## Application Build Environment

- To program the device, refer to the "Burn M4 Binary" section in the `getting-started-with-siwx917-soc` guide at `release_package/docs/index.html` to work with SiWx91x and Simplicity Studio.

### Application Configuration Parameters

- `PERSISTENT_KEY_ID` in [`psa_asymmetric_key_storage_app.c`](psa_asymmetric_key_storage_app.c) is the key unique identifier (UID) stored in Third Generation Non-Volatile Memory (NVM3).
- The `KEY_SIZE_BITS` macro in [`psa_asymmetric_key_storage_app.c`](psa_asymmetric_key_storage_app.c) is the size of the plain private key in bits.
- `KEY_MAX_SIZE` is the maximum size of the key buffer that stores the generated public key.
- `private_key` in [`psa_asymmetric_key_storage_app.c`](psa_asymmetric_key_storage_app.c) is the private key to import.
- The generated public key replaces the private key in `key_attributes`.
- `Public_key` in [`psa_asymmetric_key_storage_app.c`](psa_asymmetric_key_storage_app.c) is the generated and exported public key.
- The default algorithm for asymmetric key generation is ECDH.
- The default ECC curve is SECP256R1.
- The default key size is 256 bits.
- To change the ECC curve and key size, change the corresponding macro in [`psa_asymmetric_key_storage_app.c`](psa_asymmetric_key_storage_app.c) (`psa_set_key_type()`), and change `KEY_MAX_SIZE` to the length of the generated public key.

> **Note**: For recommended settings, refer to the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

## Test the Application

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application.
- Flash, run, and debug the application.

### Expected Output

  ![output](resources/readme/output.png)

For related information, see the following application note:

* [AN1311: Integrating Crypto Functionality Using PSA Crypto Compared to Mbed TLS Guide](https://www.silabs.com/documents/public/application-notes/an1311-mbedtls-psa-crypto-porting-guide.pdf)

## Troubleshooting

- If the project does not build, ensure Simplicity Studio and the WiSeConnect extension are installed and the board is connected.
- If the device is not detected, reinstall the connectivity firmware and check USB drivers.

## Resources

- [WiSeConnect Getting Started](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/)
- [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/)
- [SiWx91x SoC Documentation](https://docs.silabs.com/wiseconnect/latest/)

## Report Bugs/Support

For issues and support, use the [Silicon Labs Community](https://www.silabs.com/community) or your normal support channel.
