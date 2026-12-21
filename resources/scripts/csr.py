#!/usr/bin/env python3
"""Assemble a PKCS#10 CSR PEM (or CRI C array) from SPKI and an on-device signature.

Usage (unchanged):
  python csr.py body "<SPKI_HEX>"
  python csr.py pem  "<SPKI_HEX>" "<SIG_HEX>"

CN is fixed to "device" to match build_cri.py / issue_ondevice_client.py Phase-1 flow.
Prefer build_cri.py for the sample_csr_tbs[] array used in app.c.
"""

from __future__ import annotations

import base64
import sys


def tlv(tag: int, content: bytes) -> bytes:
    n = len(content)
    if n < 128:
        length = bytes([n])
    elif n < 256:
        length = bytes([0x81, n])
    else:
        length = bytes([0x82, (n >> 8) & 0xFF, n & 0xFF])
    return bytes([tag]) + length + content


def cri_from_spki(spki: bytes) -> bytes:
    cn = b"device"
    attr = tlv(0x30, tlv(0x06, bytes.fromhex("550403")) + tlv(0x13, cn))
    name = tlv(0x30, tlv(0x31, attr))
    body = tlv(0x02, b"\x00") + name + spki + bytes.fromhex("A000")
    return tlv(0x30, body)


def hexarg(s: str) -> bytes:
    return bytes.fromhex("".join(s.split()))


def main() -> int:
    if len(sys.argv) < 3 or sys.argv[1] not in ("body", "pem"):
        print(__doc__, file=sys.stderr)
        return 2
    if sys.argv[1] == "pem" and len(sys.argv) < 4:
        print(__doc__, file=sys.stderr)
        return 2

    try:
        spki = hexarg(sys.argv[2])
    except ValueError as exc:
        print(f"Invalid SPKI hex: {exc}", file=sys.stderr)
        return 2

    cri = cri_from_spki(spki)
    if sys.argv[1] == "body":
        print("static const uint8_t sample_csr_tbs[] = {")
        for i in range(0, len(cri), 12):
            print("  " + ", ".join(f"0x{b:02X}" for b in cri[i : i + 12]) + ",")
        print("};")
        return 0

    try:
        sig = hexarg(sys.argv[3])
    except ValueError as exc:
        print(f"Invalid SIG hex: {exc}", file=sys.stderr)
        return 2

    alg = bytes.fromhex("300A06082A8648CE3D040302")
    csr = tlv(0x30, cri + alg + tlv(0x03, b"\x00" + sig))
    print("-----BEGIN CERTIFICATE REQUEST-----")
    print(base64.encodebytes(csr).decode().strip())
    print("-----END CERTIFICATE REQUEST-----")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
