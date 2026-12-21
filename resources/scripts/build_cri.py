#!/usr/bin/env python3
"""Build PKCS#10 CertificationRequestInfo (CRI) DER for sample_csr_tbs[] in app.c.

Usage:
  python build_cri.py <SPKI_HEX> [CN]

  SPKI_HEX: concatenated hex from the board log (SPKI: lines), no spaces required.
  CN:       subject CN (default: device). Keep "device" for issue_ondevice_client.py.

Example:
  python build_cri.py 3059301306072A8648CE3D020106082A8648CE3D03010703420004...
"""

from __future__ import annotations

import sys


def der_length(n: int) -> bytes:
    if n < 0:
        raise ValueError("negative length")
    if n < 128:
        return bytes([n])
    if n < 256:
        return bytes([0x81, n])
    if n < 65536:
        return bytes([0x82, (n >> 8) & 0xFF, n & 0xFF])
    raise ValueError(f"DER length too large: {n}")


def tlv(tag: int, content: bytes) -> bytes:
    return bytes([tag]) + der_length(len(content)) + content


def build_cri(spki: bytes, cn: bytes) -> bytes:
    attr_type = tlv(0x06, bytes.fromhex("550403"))  # OID 2.5.4.3 (commonName)
    attr_value = tlv(0x13, cn)  # PrintableString CN
    rdn = tlv(0x30, attr_type + attr_value)
    name = tlv(0x30, tlv(0x31, rdn))
    version = tlv(0x02, b"\x00")
    attributes = bytes.fromhex("A000")  # [0] IMPLICIT empty attributes
    body = version + name + spki + attributes
    return tlv(0x30, body)


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__, file=sys.stderr)
        return 2

    spki_hex = "".join(sys.argv[1].split())
    cn = sys.argv[2].encode("ascii") if len(sys.argv) > 2 else b"device"

    try:
        spki = bytes.fromhex(spki_hex)
    except ValueError as exc:
        print(f"Invalid SPKI hex: {exc}", file=sys.stderr)
        return 2

    if not spki or spki[0] != 0x30:
        print("Warning: SPKI usually starts with 0x30 (SEQUENCE). Check your paste.", file=sys.stderr)

    cri = build_cri(spki, cn)
    print(f"/* CRI length = {len(cri)} bytes, CN = {cn.decode('ascii', errors='replace')} */")
    print("static const uint8_t sample_csr_tbs[] = {")
    for i in range(0, len(cri), 12):
        row = ", ".join(f"0x{b:02X}" for b in cri[i : i + 12])
        print(f"  {row},")
    print("};")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
