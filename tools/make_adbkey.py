#!/usr/bin/env python3
"""Make adbkey.h: the RSA key your car uses to log in to your phone's USB debugging.

  pip install cryptography
  python3 tools/make_adbkey.py apps/usb-link/adbkey.h

KEEP adbkey.h AND THE USBLINK.DLL YOU BUILD WITH IT PRIVATE. Anyone who has either can log in to your phone over ADB.
Both are in .gitignore. To cancel a key: phone > Developer options > Revoke USB debugging authorisations.
"""
import base64, os, struct, sys
from cryptography.hazmat.primitives.asymmetric import rsa

out = sys.argv[1] if len(sys.argv) > 1 else "adbkey.h"
if os.path.exists(out):
    sys.exit(f"{out} already exists. Delete it first if you really want a new key (the phone will ask again).")
key = rsa.generate_private_key(public_exponent=65537, key_size=2048).private_numbers()
n, d = key.public_numbers.n, key.d
n0inv = (-pow(n, -1, 1 << 32)) % (1 << 32)
rr = pow(1 << 2048, 2, n)
limbs = lambda v: ",".join("0x%08X" % ((v >> (32 * i)) & 0xFFFFFFFF) for i in range(64))
# Android's public key format: word count, n0inv, modulus, R^2 mod n, exponent (all little-endian)
pub = struct.pack("<II", 64, n0inv) + n.to_bytes(256, "little") + rr.to_bytes(256, "little") + struct.pack("<I", 65537)
text = f"""/* PRIVATE KEY. Made by tools/make_adbkey.py. Never publish this file or a USBLINK.DLL built with it. */
static const U KN[64]={{{limbs(n)}}};
static const U KD[64]={{{limbs(d)}}};
static const U KRR[64]={{{limbs(rr)}}};
#define KN0INV 0x{n0inv:08X}u
static const char KPUB[]="{base64.b64encode(pub).decode()} headunit@car";
"""
fd = os.open(out, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
with os.fdopen(fd, "w") as f:
    f.write(text)
print("wrote", out, "- keep it private")
