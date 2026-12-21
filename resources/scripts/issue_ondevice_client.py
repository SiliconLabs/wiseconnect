#!/usr/bin/env python3
"""Issue an on-device client certificate from a board UART log and the Lab EAP CA.

The private key stays on the board. This script only signs the public key.

Usage:
  python issue_ondevice_client.py --log serial.txt --lab-ca C:\\IOTREQ\\lab-ca --project .
  python issue_ondevice_client.py --spki <hex> --cri <hex> --sig <hex> --lab-ca ... --project ...
"""

from __future__ import annotations

import argparse
import re
from datetime import datetime, timedelta, timezone
from pathlib import Path

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, padding, rsa
from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID


def tlv(tag: int, content: bytes) -> bytes:
    n = len(content)
    if n < 128:
        length = bytes([n])
    elif n < 256:
        length = bytes([0x81, n])
    else:
        length = bytes([0x82, (n >> 8) & 0xFF, n & 0xFF])
    return bytes([tag]) + length + content


def hex_from_log(text: str, label: str) -> bytes:
    pattern = re.compile(rf"^{label}:\s*([0-9A-Fa-f ]+)\s*$", re.MULTILINE)
    lines = [match.group(1) for match in pattern.finditer(text)]
    if not lines:
        raise SystemExit(f"no {label}: lines in log")
    compact = re.sub(r"[^0-9A-Fa-f]", "", "".join(lines))
    if len(compact) % 2:
        raise SystemExit(f"{label} hex has an odd number of digits")
    return bytes.fromhex(compact)


def hexarg(value: str) -> bytes:
    compact = re.sub(r"[^0-9A-Fa-f]", "", value)
    if len(compact) % 2:
        raise SystemExit("hex argument has an odd number of digits")
    return bytes.fromhex(compact)


def c_string_array(name: str, pem: str, comment: str) -> str:
    pem = pem.replace("\r\n", "\n").strip() + "\n"
    rows = pem.splitlines()
    lines = [
        "#pragma once",
        "",
        f"/* {comment} */",
        f'const unsigned char {name}[] = "' + rows[0] + r'\n"',
    ]
    for index, line in enumerate(rows[1:]):
        row = '                                 "' + line + r'\n"'
        if index == len(rows[1:]) - 1:
            row += ";"
        lines.append(row)
    return "\n".join(lines) + "\n"


def pem_certs(text: str) -> list[x509.Certificate]:
    text = text.replace("\\n", "\n").replace('"', "\n")
    found = []
    for match in re.finditer(
        r"-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----",
        text,
        re.S,
    ):
        lines = [line.strip() for line in match.group(0).splitlines()]
        pem = "\n".join(line for line in lines if line) + "\n"
        found.append(x509.load_pem_x509_certificate(pem.encode("ascii")))
    return found


def verify_cert_with_ca(ca_cert: x509.Certificate, cert: x509.Certificate) -> None:
    """Verify cert was signed by ca_cert. Supports RSA and EC lab CAs."""
    public = ca_cert.public_key()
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
        raise SystemExit(f"unsupported CA key type: {type(public).__name__}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--log", type=Path, help="UART log with SPKI:/CRI:/SIG: lines")
    parser.add_argument("--spki", help="SPKI hex")
    parser.add_argument("--cri", help="CRI hex")
    parser.add_argument("--sig", help="SIG hex")
    parser.add_argument(
        "--lab-ca",
        type=Path,
        default=Path(r"C:/IOTREQ/lab-ca"),
        help="Folder containing ca.crt and ca.key (override if your lab CA is elsewhere)",
    )
    parser.add_argument(
        "--project",
        type=Path,
        default=Path("."),
        help="Example folder that contains app.c (wifi_ec_client.pem.h is written here)",
    )
    args = parser.parse_args()

    if args.log:
        text = args.log.read_text(encoding="utf-8", errors="replace")
        cri = hex_from_log(text, "CRI")
        sig = hex_from_log(text, "SIG")
        if re.search(r"^SPKI:", text, re.M):
            spki = hex_from_log(text, "SPKI")
        else:
            # Sign-only log often has no SPKI line; take P-256 SPKI (91 bytes) from the CRI.
            idx = cri.find(b"\x30\x59\x30\x13")
            if idx < 0:
                raise SystemExit("log has no SPKI and CRI does not embed a P-256 SPKI")
            spki = cri[idx : idx + 91]
    else:
        if not (args.spki and args.cri and args.sig):
            parser.error("provide --log, or all of --spki --cri --sig")
        spki = hexarg(args.spki)
        cri = hexarg(args.cri)
        sig = hexarg(args.sig)

    lab = args.lab_ca
    project = args.project
    ca_key_path = lab / "ca.key"
    ca_crt_path = lab / "ca.crt"
    if not ca_key_path.is_file() or not ca_crt_path.is_file():
        raise SystemExit(f"Lab CA files missing under {lab} (need ca.key and ca.crt)")

    ca_key = serialization.load_pem_private_key(ca_key_path.read_bytes(), password=None)
    ca_cert = x509.load_pem_x509_certificate(ca_crt_path.read_bytes())

    header_path = project / "wifi_enterprise_ca.pem.h"
    if header_path.is_file():
        header_cas = pem_certs(header_path.read_text(encoding="ascii"))
        if len(header_cas) != 1 or header_cas[0].public_bytes(serialization.Encoding.DER) != ca_cert.public_bytes(
            serialization.Encoding.DER
        ):
            raise SystemExit("wifi_enterprise_ca.pem.h is not the same Lab EAP CA as --lab-ca")

    alg = bytes.fromhex("300A06082A8648CE3D040302")
    csr_der = tlv(0x30, cri + alg + tlv(0x03, b"\x00" + sig))
    csr = x509.load_der_x509_csr(csr_der)
    if not csr.is_signature_valid:
        raise SystemExit("CSR signature is invalid; run validate_ondevice.py and resign before issuing")
    csr_spki = csr.public_key().public_bytes(
        serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo
    )
    if csr_spki != spki:
        raise SystemExit("CSR public key does not match the SPKI from the log")
    cn = csr.subject.get_attributes_for_oid(NameOID.COMMON_NAME)[0].value
    # Phase-1 lab flow and FreeRADIUS examples use CN=device; keep that contract.
    if cn != "device":
        raise SystemExit(f"CSR CN is {cn}, expected device (use build_cri.py with CN=device)")

    now = datetime.now(timezone.utc)
    cert = (
        x509.CertificateBuilder()
        .subject_name(x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, cn)]))
        .issuer_name(ca_cert.subject)
        .public_key(csr.public_key())
        .serial_number(x509.random_serial_number())
        .not_valid_before(now - timedelta(minutes=1))
        .not_valid_after(now + timedelta(days=825))
        .add_extension(x509.BasicConstraints(ca=False, path_length=None), critical=True)
        .add_extension(
            x509.KeyUsage(
                digital_signature=True,
                key_encipherment=False,
                content_commitment=False,
                data_encipherment=False,
                key_agreement=False,
                key_cert_sign=False,
                crl_sign=False,
                encipher_only=False,
                decipher_only=False,
            ),
            critical=True,
        )
        .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.CLIENT_AUTH]), critical=False)
        .sign(ca_key, hashes.SHA256())
    )
    verify_cert_with_ca(ca_cert, cert)
    issued_spki = cert.public_key().public_bytes(
        serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo
    )
    if issued_spki != spki:
        raise SystemExit("issued certificate public key does not match the device SPKI")

    pem = cert.public_bytes(serialization.Encoding.PEM).decode("ascii")
    body_lines = [line for line in pem.splitlines() if not line.startswith("-----")]
    if any(len(line) != 64 for line in body_lines[:-1]) or any(
        "\x00" in line or "\r" in line for line in pem.splitlines()
    ):
        raise SystemExit("PEM line format is not safe to load on the NWP")

    project.mkdir(parents=True, exist_ok=True)
    (project / "device.crt").write_bytes(pem.encode("ascii"))
    (project / "wifi_ec_client.pem").write_bytes(pem.encode("ascii"))
    (project / "wifi_ec_client.pem.h").write_bytes(
        c_string_array(
            "wifi_ec_client",
            pem,
            "On-device P-256 client certificate, CN=device, signed by Lab EAP CA. Public key only.",
        ).encode("ascii")
    )
    print(f"Issued CN={cn} serial={cert.serial_number}")
    print(f"Not after {cert.not_valid_after_utc.isoformat()}")
    print(f"SPKI match: {issued_spki == spki}")
    print(f"Wrote {project / 'device.crt'}")
    print(f"Wrote {project / 'wifi_ec_client.pem'}")
    print(f"Wrote {project / 'wifi_ec_client.pem.h'}")
    print("Next: set INSTALL_SIGNED_CLIENT_CERT to 1, rebuild, and flash.")


if __name__ == "__main__":
    main()
