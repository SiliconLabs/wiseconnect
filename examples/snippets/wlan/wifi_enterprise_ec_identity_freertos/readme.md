# Wi-Fi - Enterprise EC Identity (EAP-TLS)

## High-Level Overview

SiWx91x example that generates an on-device P-256 identity, signs a Certification Request Info (CRI / CSR TBS) in the Network Processor (NWP), loads the enterprise Certificate Authority (CA), and installs the CA-signed client certificate for WPA2-Enterprise Extensible Authentication Protocol – Transport Layer Security (EAP-TLS).

This application is based on the Enterprise Client example. It uses Wi-Fi `sl_net_generate_and_set_credential` and Platform crypto `sl_si91x_csr_sign` instead of provisioning a host-held private key. The private key never leaves the device in the on-device flow.

### Project Files

| Project | File |
|---|---|
| Wi-Fi - Host Enterprise EC Identity FreeRTOS (SPI) | `wifi_host_enterprise_ec_identity_freertos_spi.slcp` |
| Wi-Fi - SoC Enterprise EC Identity FreeRTOS | `wifi_soc_enterprise_ec_identity_freertos.slcp` |
| Wi-Fi - SoC Enterprise EC Identity FreeRTOS (PSRAM) | `wifi_soc_enterprise_ec_identity_freertos_psram.slcp` |

## Purpose/Scope

Demonstrate the Phase-1 EC identity APIs:

1. `sl_net_generate_and_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID_KEY(key_id), SL_NET_GENERATE_EC_PRIVATE_KEY, ...)` generates a P-256 key in the NWP and returns the SubjectPublicKeyInfo (SPKI). The private key never leaves the device.
2. Platform `sl_si91x_csr_sign()` signs a host-built CertificationRequestInfo (CSR TBS / CRI) with ECDSA-SHA256 through the crypto command path.
3. `sl_net_set_credential` with legacy `SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID` (= 5) and `SL_NET_SIGNING_CERTIFICATE` loads the enterprise CA.
4. `sl_net_set_credential(SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID, SL_NET_PUBLIC_KEY, ...)` installs the CA-signed client certificate into the public-key slot for the on-device identity.
5. Optional: `sl_net_delete_credential(..., SL_NET_DELETE_EC_PRIVATE_KEY)` then regenerate if the slot is already in use (`SL_STATUS_EC_KEY_ALREADY_EXISTS` / `SL_STATUS_EC_IDENTITY_IN_USE`).

`key_id` is a host-supplied identity identifier encoded in the credential ID via `SL_NET_WIFI_EAP_CLIENT_CREDENTIAL_ID_KEY`. It is not a SET_CERT `cert_index`. The client certificate is stored in the existing EAP client certificate / public-key slot.

`eap_flags` must include `SL_WIFI_EAP_ECDHE_ECDSA_AES128_SHA`, `SL_WIFI_EAP_ECDHE_ECDSA_AES256_SHA`, and `SL_WIFI_EAP_ECDHE_ECDSA_AES128_SHA256`. The NWP offers ECDHE-ECDSA and secp256r1 only when at least one of those bits is set. Signing with an empty slot returns `SL_STATUS_EC_KEY_NOT_FOUND`.

## Prerequisites/Set up Requirements

Use the same hardware, FreeRADIUS, and WPA2-Enterprise AP setup as [Wi-Fi - Enterprise Client Mode](https://github.com/SiliconLabs/wiseconnect/blob/v4.2.0-content-for-docs/examples/snippets/wlan/enterprise_client/readme.md).

PC-side helpers used in Steps 2–4 live under WiSeConnect SDK `resources/scripts/` (`build_cri.py`, `validate_ondevice.py`, `csr.py`, `issue_ondevice_client.py`). Generated headers (`wifi_enterprise_ca.pem.h`, `wifi_ec_client.pem.h`) are created during Steps 4–5 and are **not** shipped inside this example folder.

**Notes before running the scripts:**

- Python 3 and the `cryptography` package are required: `pip install cryptography`
- Phase-1 tooling expects CN=`device` (use that with `build_cri.py`)
- For `issue_ondevice_client.py`, set `--project` to **this example folder** (the directory that contains `app.c`) so `wifi_ec_client.pem.h` is written next to `app.c`
- Pass `--lab-ca` if your CA folder is not `C:\IOTREQ\lab-ca` (that folder must contain `ca.crt` and `ca.key`)

## Application Build Environment

Open `app.c` and configure:

| Macro / setting | Purpose |
|-----------------|---------|
| `WIFI_ACCESS_POINT_SSID` | Enterprise SSID |
| `EC_IDENTITY_KEY_ID` | Host-supplied identity id (Phase-1: `0` only) |
| EAP username / password in `wifi_client_enterprise_eap_credential` | Must match FreeRADIUS (`user` / `12345678`) |
| `INSTALL_SIGNED_CLIENT_CERT` | `0` = generate or sign (default); `1` = load CA + client cert and join |
| `USE_OFF_DEVICE_EC_KEY` | `0` = on-device P-256 identity (default); `1` = off-device (load PKCS#8 key + cert from headers) |

Default security is `SL_WIFI_WPA2_ENTERPRISE` with `SL_WIFI_EAP_TLS_ENCRYPTION`.

### Stages (on-device path)

Keep `USE_OFF_DEVICE_EC_KEY` at `0` for the entire on-device procedure.

| Phase | `INSTALL_SIGNED_CLIENT_CERT` | `sample_csr_tbs[]` | Behavior |
|-------|------------------------------|--------------------|----------|
| Phase 1 — Generate key | `0` | 5-byte sample `{ 0x30, 0x03, 0x02, 0x01, 0x00 }` | Clear legacy EAP private-key slot, delete previous EC identity, generate new P-256 key, print SPKI |
| Phase 2 — Sign CRI | `0` | Real CRI array from `resources/scripts/build_cri.py` (length > 5) | Sign existing on-device key only — **do not** clear or regenerate |
| Phase 3 — Join | `1` | Not compiled in | Load enterprise CA + CA-signed client certificate and join; leave the legacy private-key slot empty |

**Important (SiWx9117):** Clearing the legacy EAP private-key slot or deleting the EC identity after Phase 1 can destroy the key that the CRI was built for. Do not reflash Phase 1 after you have built a CRI from that SPKI unless you intentionally start over.

---

## On-Device Validation Procedure

This section is the recommended end-to-end validation of the on-device EC identity path (three phases + PC-side CRI / certificate tooling).

### Step 1 — Generate key (Phase - 1)

1. In `app.c`, set both macros to `0`:

   ```c
   #define INSTALL_SIGNED_CLIENT_CERT 0
   #define USE_OFF_DEVICE_EC_KEY      0
   ```

2. Set `sample_csr_tbs[]` to the 5-byte sample (this only exercises the generate path; it must stay length 5 so the app does **not** enter the sign branch):

   ```c
   static const uint8_t sample_csr_tbs[] = { 0x30, 0x03, 0x02, 0x01, 0x00 };
   ```

3. Rebuild in Simplicity Studio and flash the board.
4. Open a serial terminal. The log must show:

   ```text
   Cleared legacy EAP private-key slot
   Deleted previous on-device EC identity
   Generated new P-256 identity, SPKI length=91
   SPKI: ...
   ```

   Notes:

   - If there was no previous identity, you may see `No previous EC identity to delete (...)` instead of `Deleted previous on-device EC identity`. That is acceptable.

5. Copy **all** `SPKI:` hex lines into one hex string (spaces optional).

**Warning:** If you do this step twice, the second phase destroys the first key. Keep only the **last** SPKI and rebuild the CRI from that SPKI.

---

### Step 2 — Build CRI on the PC and sign on device (Phase - 2)

From the WiSeConnect SDK root (or with `resources/scripts` on `PATH`):

```powershell
python resources\scripts\build_cri.py "<PASTE_SPKI_HEX>" device
```

Keep the CN argument as `device` (or omit it; `device` is the default). `issue_ondevice_client.py` expects CN=`device`.

Paste the printed `static const uint8_t sample_csr_tbs[] = { ... };` into `app.c`, replacing the 5-byte array.

Leave both macros at `0`:

```c
#define INSTALL_SIGNED_CLIENT_CERT 0
#define USE_OFF_DEVICE_EC_KEY      0
```

Rebuild and flash.

Expected log:

```text
Signing existing key, CRI length=117
CRI: ...
CSR signed, signature length=...
SIG: ...
```

You must **not** see `Cleared`, `Deleted`, or `Generated`. Those messages mean the key was wiped and the CRI no longer matches the device key — restart from Step 1.

Save the full serial log to a text file, for example `serial.txt`.

---

### Step 3 — Validate before issuing a certificate

From the WiSeConnect SDK root:

```powershell
python resources\scripts\validate_ondevice.py --log serial.txt
```

All checks must pass. If any fail, do **not** issue a certificate. Go back to Step 1 (generate a new key and rebuild the CRI).

Optional CSR assembly (PEM file for inspection or alternate CA tooling; CN is fixed to `device`):

```powershell
python resources\scripts\csr.py pem "<SPKI_HEX>" "<SIG_HEX>" > device.csr
```

---

### Step 4 — Issue the client certificate (creates files)

This creates board-specific certificate files. The issuer also rejects an invalid CSR signature, so Step 3 must have passed.

From the WiSeConnect SDK root, point `--project` at this example folder (so `wifi_ec_client.pem.h` is written next to `app.c`):

```powershell
python resources\scripts\issue_ondevice_client.py --log serial.txt --lab-ca C:\IOTREQ\lab-ca --project examples\snippets\wlan\wifi_enterprise_ec_identity_freertos
```

If your lab CA is elsewhere, change `--lab-ca` to that folder (it must contain `ca.crt` and `ca.key`).

**Files created by this step** (under `--project`):

| Created file | Where to place it |
|--------------|-------------------|
| `device.crt` / `wifi_ec_client.pem` | Example folder (reference only) |
| `wifi_ec_client.pem.h` | Next to `app.c` (required for the join build) |

Optional post-issue check (pass your CA PEM explicitly):

```powershell
python resources\scripts\validate_ondevice.py --log serial.txt --cert examples\snippets\wlan\wifi_enterprise_ec_identity_freertos\wifi_ec_client.pem --ca C:\IOTREQ\lab-ca\ca.crt
```

Also confirm `wifi_enterprise_ca.pem.h` (enterprise CA) is on the include path for Phase 3. Generate it from your enterprise CA. The array symbol must be named `wifi_enterprise_ca`.

Check that RADIUS will trust the issued client certificate:

```bash
openssl verify -CAfile /usr/local/etc/raddb/certs/client-ca-bundle.pem wifi_ec_client.pem
```

Expected: `OK`

---

### Step 5 — Join (Phase - 3)

1. Set `INSTALL_SIGNED_CLIENT_CERT` to `1`.
2. Leave `USE_OFF_DEVICE_EC_KEY` at `0`.
3. Confirm `wifi_ec_client.pem.h` and `wifi_enterprise_ca.pem.h` are in the project (next to `app.c` / include path).
4. **Rebuild** in Simplicity Studio (important: do not reflash an old binary from Phase 1 or Phase 2).
5. Flash the new image.

Expected board log:

```text
Wi-Fi client interface up Success (on-device P-256)
Loaded enterprise CA certificate
Loaded on-device client certificate into public-key slot
Wi-Fi client connected
IP address of the client: 192.168.50.x
```

Expected FreeRADIUS (`radiusd -X`) end state: **Access-Accept** for `user`, with a completed TLS handshake (ECDHE-ECDSA / secp256r1).

Do **not** load an off-device PKCS#8 private key on this phase. Writing `SL_NET_PRIVATE_KEY` on the legacy EAP client credential ID can make the NWP ignore the on-device identity, and on SiWx9117 deleting that slot again can erase the EC identity.


## Test the Application (summary)

1. Create the SoC, NCP, or PSRAM project from this folder in Simplicity Studio.
2. Follow Steps 1–5 under [On-Device Validation Procedure](#on-device-validation-procedure).
3. Confirm generate (Phase 1) and sign (Phase 2) logs succeed and that `validate_ondevice.py` passes before issuing a certificate.
4. After Phase 3, confirm the station joins, prints an IPv4 address, and FreeRADIUS shows Access-Accept.

## Additional Information

RADIUS and AP configuration steps match the Enterprise Client example.

## Report Bugs and Get Support

See the [WiSeConnect support page](https://docs.silabs.com/wiseconnect/latest/).
