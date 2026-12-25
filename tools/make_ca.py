#!/usr/bin/env python3
"""Erzeugt sat_tracker/ca_certs.h: Stammzertifikate, mit denen das Gerät celestrak.org prüft.

    pip install certifi cryptography
    python3 tools/make_ca.py

CelesTrak nutzt zurzeit (Dezember 2026) Sectigo. Die übrigen verbreiteten Aussteller sind dabei,
damit das Gerät einen Wechsel übersteht. Quelle ist die Mozilla-Liste aus certifi.
"""
import re
from pathlib import Path

import certifi
from cryptography import x509
from cryptography.hazmat.primitives import hashes

NAMES = ["Sectigo Public Server Authentication Root R46", "Sectigo Public Server Authentication Root E46",
         "USERTrust RSA Certification Authority", "USERTrust ECC Certification Authority",
         "ISRG Root X1", "ISRG Root X2", "DigiCert Global Root G2", "GTS Root R1", "GTS Root R4"]
ROOT = Path(__file__).resolve().parent.parent


def main():
    found = {}
    for pem in re.findall(r"-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----", Path(certifi.where()).read_text(), re.S):
        cert = x509.load_pem_x509_certificate(pem.encode())
        cn = cert.subject.get_attributes_for_oid(x509.NameOID.COMMON_NAME)
        if cn and cn[0].value in NAMES:
            found[cn[0].value] = (cert, pem)
    missing = set(NAMES) - set(found)
    assert not missing, missing
    out = ["// ERZEUGT von tools/make_ca.py – nicht von Hand ändern.", "// Stammzertifikate aus der Mozilla-Liste (certifi).",
           "#pragma once", "", "static const char CA_CERTS[] ="]
    for name in NAMES:
        cert, pem = found[name]
        out.append(f"  // {name}, gültig bis {cert.not_valid_after_utc:%d.%m.%Y}, SHA-256 {cert.fingerprint(hashes.SHA256()).hex()[:16]}…")
        out += [f'  "{line}\\n"' for line in pem.splitlines()]
    out[-1] += ";"
    (ROOT / "sat_tracker/ca_certs.h").write_text("\n".join(out) + "\n", encoding="utf-8")
    print(len(found), "Zertifikate")


if __name__ == "__main__":
    main()
