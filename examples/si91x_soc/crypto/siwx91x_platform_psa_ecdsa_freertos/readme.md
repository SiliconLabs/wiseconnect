# SiWx91x Platform - PSA ECDSA FreeRTOS

## Table of Contents

- [SiWx91x Platform - PSA ECDSA FreeRTOS](#siwx91x-platform---psa-ecdsa-freertos)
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

- This application contains example code that demonstrates the Platform Security Architecture (PSA) Elliptic Curve Digital Signature Algorithm (ECDSA) functionality.
- This application uses hardware accelerators for key generation of SECPR1 curves and the network wireless processor (NWP) for signature generation and verification.
- Key generation, signing, and verification use the P-256 curve.

## Prerequisites/Setup Requirements

### Hardware Requirements

  - Windows PC
  - Silicon Labs SiWx91x Evaluation Kit [WPK (BRD4002) + BRD4338A]
  - For the Wrap Key feature of this application to work, program the keys and enable secure boot (`ta_secure_boot`) on the device.

### Software Requirements

- Simplicity Studio

### Setup Diagram

  ![Figure: Introduction](resources/readme/image508a.png)

## Getting Started

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- [Install Simplicity Studio](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-simplicity-studio)
- [Install WiSeConnect extension](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#install-the-wi-se-connect-extension)
- [Connect your device to the computer](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#connect-si-wx91x-to-computer)
- [Upgrade your connectivity firmware](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#update-si-wx91x-connectivity-firmware)
- [Create a Studio project](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-developing-for-silabs-hosts/#create-a-project)

For details on the project folder structure, see the [WiSeConnect Examples](https://docs.silabs.com/wiseconnect/latest/wiseconnect-examples/#example-folder-structure) page.

## Application Build Environment

- To program the device, refer to the "Burn M4 Binary" section in the `getting-started-with-siwx917-soc` guide at `release_package/docs/index.html` to work with SiWx91x and Simplicity Studio.

### Application Configuration Parameters

Curve: `SL_SI91X_ECC_SECP256R1`

| Macro | Size |
|---------------| ------------------|
| `SL_SI91X_PRIVATE_KEY_SIZE` | 32 |
| `SL_SI91X_PUBLIC_KEY_SIZE` | 65 |

- The default Elliptic Curve Cryptography (ECC) curve is SECP256R1. P-192 and P-224 are not selectable with this Mbed TLS 4 package.
- The default private key size is 256 bits.
- The default public key size corresponds to the 256-bit private key size.
- The default Secure Hash Algorithm (SHA) is SHA-256. SHA-384 and SHA-512 are not supported.
- To change the SHA algorithm, set `psa_key_algorithm` to `PSA_ALG_ECDSA(PSA_ALG_SHA_XXX)` in [`psa_ecdsa_app.c`](psa_ecdsa_app.c).
- To wrap the input private key and use it, set the `WRAP_INPUT_KEYS` macro to `1` in [`psa_ecdsa_app.c`](psa_ecdsa_app.c).
- To use a wrapped private key directly, set the `IMPORT_WRAPPED_KEYS` macro to `1` in [`psa_ecdsa_app.c`](psa_ecdsa_app.c).

> **Note**: For recommended settings, refer to the [recommendations guide](https://docs.silabs.com/wiseconnect/latest/wiseconnect-developers-guide-prog-recommended-settings/).

> **Note**: To enable sideband crypto, use one of the following methods, depending on your workflow:
>
> **Option 1 — Edit the example's `.slcp` file (the `.slcp` inside the example folder, not the project `.slcp`):**
>
> Add the `define` entry at example scope:
>
> ```yaml
> define:
>   - name: SL_SI91X_SIDE_BAND_CRYPTO
> ```
>
> **Option 2 — Add the macro using Configurators 2.0:**
>
> 1. Create the desired PSA example project and open it in any compatible integrated development environment (IDE).
> 2. In **Project Explorer**, right-click the project and select **Open Configurators 2.0**.
>
>    ![Right-click menu — Open Configurators 2.0](resources/readme/sideband_open_configurators.png)
>
> 3. In the configurator view, switch to the **Build Configurator** tab.
>
>    ![Configurators 2.0 — Build Configurator tab](resources/readme/sideband_build_configurator.png)
>
> 4. Under **Compiler Flags → C**, add `-DSL_SI91X_SIDE_BAND_CRYPTO` to the options list and save the configuration.
>
>    ![Build Configurator — Compiler Flags](resources/readme/sideband_compiler_flags.png)
>
> 5. **Clean** the project and then **rebuild** it for the change to take effect.

## Test the Application

Refer to the instructions [here](https://docs.silabs.com/wiseconnect/latest/wiseconnect-getting-started/) to:

- Build the application.
- Flash, run, and debug the application.
- Check the application output.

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
