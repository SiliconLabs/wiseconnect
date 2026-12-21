#!/usr/bin/env python3
"""Validate an on-device EC identity CSR before it is turned into a client certificate.

The board log is the source of truth. This script rebuilds the CertificationRequestInfo
from the logged SPKI, compares it to the logged CRI, checks the ECDSA signature
encoding, and verifies that signature with the public key. If a certificate is
given, it also checks that the certificate key is the same SPKI and that the PEM
has no extra bytes.

Usage:
  python scripts/validate_ondevice.py --log serial.txt
  python scripts/validate_ondevice.py --spki <hex> --cri <hex> --sig <hex>
  python scripts/validate_ondevice.py --log serial.txt --cert wifi_ec_client.pem --ca lab-ca.crt

Exit status is 0 only when every check passes.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

from cryptography import x509
from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, padding, rsa, utils
from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature


def der_length(n: int) -> bytes:
    if n < 128:
        return bytes([n])
    if n < 256:
        return bytes([0x81, n])
    return bytes([0x82, (n >> 8) & 0xFF, n & 0xFF])


def tlv(tag: int, content: bytes) -> bytes:
    return bytes([tag]) + der_length(len(content)) + content


def build_cri(spki: bytes, cn: bytes = b"device") -> bytes:
    attr = tlv(0x30, tlv(0x06, bytes.fromhex("550403")) + tlv(0x13, cn))
    name = tlv(0x30, tlv(0x31, attr))
    body = tlv(0x02, b"\x00") + name + spki + bytes.fromhex("A000")
    return tlv(0x30, body)


def parse_ecdsa_sig(sig: bytes) -> tuple[int, int]:
    """Return (r, s) or raise ValueError. Rejects trailing junk and bad INTEGERs."""
    if len(sig) < 8 or sig[0] != 0x30:
        raise ValueError(f"signature does not start with SEQUENCE (len={len(sig)})")
    seq_len = sig[1]
    body = sig[2:]
    if seq_len != len(body):
        raise ValueError(f"SEQUENCE length {seq_len} != remaining {len(body)} (stray or truncated bytes)")
    if body[0] != 0x02:
        raise ValueError("r is not an INTEGER")
    r_len = body[1]
    r_bytes = body[2 : 2 + r_len]
    rest = body[2 + r_len :]
    if not rest or rest[0] != 0x02:
        raise ValueError("s is not an INTEGER")
    s_len = rest[1]
    s_bytes = rest[2 : 2 + s_len]
    tail = rest[2 + s_len :]
    if tail:
        raise ValueError(f"{len(tail)} stray byte(s) after s: {tail.hex()}")
    if r_bytes[:1] == b"\x00" and len(r_bytes) > 1 and r_bytes[1] < 0x80:
        raise ValueError("unnecessary leading zero on r")
    if s_bytes[:1] == b"\x00" and len(s_bytes) > 1 and s_bytes[1] < 0x80:
        raise ValueError("unnecessary leading zero on s")
    if r_bytes[0] & 0x80 and r_bytes[:1] != b"\x00":
        raise ValueError("r is negative; missing 0x00 pad")
    if s_bytes[0] & 0x80 and s_bytes[:1] != b"\x00":
        raise ValueError("s is negative; missing 0x00 pad")
    return int.from_bytes(r_bytes, "big"), int.from_bytes(s_bytes, "big")


def hex_from_log(text: str, label: str) -> bytes:
    lines = []
    pattern = re.compile(rf"^{label}:\s*([0-9A-Fa-f ]+)\s*$", re.MULTILINE)
    for match in pattern.finditer(text):
        lines.append(match.group(1))
    if not lines:
        raise ValueError(f"no {label}: lines in log")
    blob = "".join(lines)
    compact = re.sub(r"[^0-9A-Fa-f]", "", blob)
    if len(compact) % 2:
        raise ValueError(f"{label} hex has an odd number of digits ({len(compact)}); a nibble was dropped")
    return bytes.fromhex(compact)


def load_pem_bytes(path: Path) -> bytes:
    data = path.read_bytes()
    if data.startswith(b"\xef\xbb\xbf"):
        raise ValueError(f"{path.name} has a UTF-8 BOM")
    if b"\x00" in data:
        raise ValueError(f"{path.name} contains a NUL")
    if b"\r" in data:
        raise ValueError(f"{path.name} contains CR bytes; use LF-only PEM")
    text = data.decode("ascii")
    if not text.endswith("\n"):
        raise ValueError(f"{path.name} does not end with a newline")
    if "\n\n" in text.strip("\n"):
        raise ValueError(f"{path.name} has a blank line inside the PEM")
    begin = text.count("-----BEGIN ")
    end = text.count("-----END ")
    if begin != 1 or end != 1:
        raise ValueError(f"{path.name} has {begin} BEGIN and {end} END markers")
    body = []
    inside = False
    for line in text.splitlines():
        if line.startswith("-----BEGIN "):
            inside = True
            continue
        if line.startswith("-----END "):
            inside = False
            continue
        if inside:
            if line != line.strip():
                raise ValueError(f"{path.name} has leading or trailing spaces on a base64 line")
            body.append(line)
    if any(len(line) != 64 for line in body[:-1]):
        raise ValueError(f"{path.name} has a base64 line that is not 64 characters")
    if body and len(body[-1]) > 64:
        raise ValueError(f"{path.name} last base64 line is longer than 64 characters")
    return data


def check(name: str, ok: bool, detail: str, failures: list[str]) -> None:
    mark = "PASS" if ok else "FAIL"
    print(f"  [{mark}] {name}: {detail}")
    if not ok:
        failures.append(name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--log", type=Path, help="UART log containing SPKI:/CRI:/SIG: lines")
    parser.add_argument("--spki", help="SPKI hex")
    parser.add_argument("--cri", help="CRI hex from the board")
    parser.add_argument("--sig", help="SIG hex from the board")
    parser.add_argument("--cn", default="device")
    parser.add_argument("--cert", type=Path, help="CA-signed client certificate PEM")
    parser.add_argument("--ca", type=Path, default=None, help="Optional CA PEM used when --cert is set")
    args = parser.parse_args()

    failures: list[str] = []
    if args.log:
        text = args.log.read_text(encoding="utf-8", errors="replace")
        spki = hex_from_log(text, "SPKI") if re.search(r"^SPKI:", text, re.M) else None
        cri = hex_from_log(text, "CRI") if re.search(r"^CRI:", text, re.M) else None
        sig = hex_from_log(text, "SIG") if re.search(r"^SIG:", text, re.M) else None
    else:
        if not args.sig or not (args.spki or args.cri):
            parser.error("provide --log, or --sig plus --spki or --cri")
        spki = bytes.fromhex(re.sub(r"[^0-9A-Fa-f]", "", args.spki)) if args.spki else None
        cri = bytes.fromhex(re.sub(r"[^0-9A-Fa-f]", "", args.cri)) if args.cri else None
        sig = bytes.fromhex(re.sub(r"[^0-9A-Fa-f]", "", args.sig))

    # Phase-1 is P-256 only: SubjectPublicKeyInfo is 91 bytes and starts with 0x30593013.
    if spki is None and cri is not None and b"\x30\x59\x30\x13" in cri:
        spki = cri[cri.index(b"\x30\x59\x30\x13") :]
        spki = spki[:91]
        print("  [INFO] SPKI taken from the CRI (generate returned 0x10115 and printed no SPKI)")
    if spki is None:
        print("FAIL: no SPKI in the log and none embedded in the CRI")
        return 1

    print("SPKI / CRI / signature")
    check("SPKI length", len(spki) == 91, f"{len(spki)} bytes (P-256 SubjectPublicKeyInfo is 91)", failures)
    check("SPKI header", spki[:2] == b"\x30\x59", spki[:4].hex() if spki else "empty", failures)
    expected = build_cri(spki, args.cn.encode("ascii"))
    if cri is None:
        check("CRI present", False, "log has no CRI: lines; flash the CRI built from this SPKI and sign again", failures)
    else:
        check("CRI matches rebuilt SPKI", cri == expected, f"logged {len(cri)} bytes, rebuilt {len(expected)} bytes", failures)
        if cri != expected:
            print("    rebuilt CRI:", expected.hex())
            print("    logged  CRI:", cri.hex())

    if sig is None:
        check("SIG present", False, "log has no SIG: lines", failures)
    else:
        try:
            r_value, s_value = parse_ecdsa_sig(sig)
            check("SIG DER", True, f"{len(sig)} bytes, r={r_value.bit_length()} bits, s={s_value.bit_length()} bits", failures)
        except ValueError as exc:
            r_value = s_value = 0
            check("SIG DER", False, str(exc), failures)
        else:
            public = serialization.load_der_public_key(spki)
            try:
                public.verify(utils.encode_dss_signature(r_value, s_value), expected, ec.ECDSA(hashes.SHA256()))
                check("SIG verifies over rebuilt CRI", True, "ECDSA-SHA256", failures)
            except InvalidSignature:
                check("SIG verifies over rebuilt CRI", False, "public key does not match this signature", failures)
            # Confirm decode_dss_signature agrees, catching a padded BIT STRING mistake.
            try:
                decode_dss_signature(sig)
                check("SIG is raw ECDSA-Sig-Value", True, "not wrapped in an extra BIT STRING", failures)
            except ValueError as exc:
                check("SIG is raw ECDSA-Sig-Value", False, str(exc), failures)

    if args.cert:
        print("Certificate")
        try:
            pem = load_pem_bytes(args.cert)
            cert = x509.load_pem_x509_certificate(pem)
            check("PEM framing", True, f"{args.cert.name} parses, {len(pem)} bytes", failures)
        except (ValueError, UnicodeDecodeError) as exc:
            check("PEM framing", False, str(exc), failures)
            cert = None
        if cert is not None:
            cert_spki = cert.public_key().public_bytes(
                serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo
            )
            check("cert SPKI == device SPKI", cert_spki == spki, f"cert {len(cert_spki)} bytes, device {len(spki)} bytes", failures)
            cn = cert.subject.get_attributes_for_oid(x509.oid.NameOID.COMMON_NAME)
            cn_text = cn[0].value if cn else ""
            check("cert CN", cn_text == args.cn, f"CN={cn_text}, expected {args.cn}", failures)
            check("cert key is P-256", cert_spki[0:2] == b"\x30\x59", "prime256v1 SPKI", failures)
            if args.ca is not None and args.ca.is_file():
                ca = x509.load_pem_x509_certificate(load_pem_bytes(args.ca))
                check("issuer is Lab CA subject", cert.issuer == ca.subject, cert.issuer.rfc4514_string(), failures)
                try:
                    public = ca.public_key()
                    if isinstance(public, rsa.RSAPublicKey):
                        public.verify(
                            cert.signature,
                            cert.tbs_certificate_bytes,
                            padding.PKCS1v15(),
                            cert.signature_hash_algorithm,
                        )
                    elif isinstance(public, ec.EllipticCurvePublicKey):
                        public.verify(
                            cert.signature,
                            cert.tbs_certificate_bytes,
                            ec.ECDSA(cert.signature_hash_algorithm),
                        )
                    else:
                        raise ValueError(f"unsupported CA key type: {type(public).__name__}")
                    check("CA signature", True, cert.signature_hash_algorithm.name, failures)
                except Exception as exc:
                    check("CA signature", False, str(exc), failures)

    print()
    if failures:
        print(f"{len(failures)} check(s) failed: {', '.join(failures)}")
        return 1
    print("All checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
