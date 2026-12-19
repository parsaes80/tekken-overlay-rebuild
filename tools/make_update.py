#!/usr/bin/env python3
"""Signs a release for the overlay's updater (overlay/update/).

  make_update.py keygen <private-key.pem>
      Makes the signing key pair once. Keep the private key out of git and back it up: without it no
      update can be published to installed copies. Put the printed public key in overlay/update/PublicKey.h.

  make_update.py sign <private-key.pem> <folder> <out-dir> [--tag TAG]
      <folder> is laid out like the game folder (zig-out/bin after `zig build`). Writes update.txt and a
      copy of every file under its release-asset name to <out-dir>; upload all of them to the release.
      The version is read from TekkenOverlay/Tekken8Overlay.dll (overlay_version in build.zig).

Needs the `cryptography` package.
"""

import argparse
import hashlib
import os
import re
import shutil
import sys

from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives.asymmetric.utils import decode_dss_signature

HEADER = "tekken-overlay-update 1"
NAME = re.compile(r"^[A-Za-z0-9._-]+$")
VERSION = re.compile(r"^[0-9]{1,9}(\.[0-9]{1,9}){0,3}$")
RESERVED = {"update", "update-previous"}  # the updater's own folders inside TekkenOverlay
USER_FILES = re.compile(r"(\.ya?ml|\.log|\.ttf|fps-diag)$", re.IGNORECASE)


def fail(message):
    sys.exit(f"error: {message}")


def keygen(path):
    if os.path.exists(path):
        fail(f"{path} exists; refusing to overwrite a signing key")
    key = ec.generate_private_key(ec.SECP256R1())
    pem = key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8,
                            serialization.NoEncryption())
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "wb") as out:
        out.write(pem)
    print(f"private key written to {path}")
    print("public key for overlay/update/PublicKey.h:")
    print(format_public_key(key.public_key()))


def public_bytes(public):
    point = public.public_bytes(serialization.Encoding.X962, serialization.PublicFormat.UncompressedPoint)
    return point[1:]  # X and Y without the 0x04 prefix


def format_public_key(public):
    data = public_bytes(public)
    rows = [", ".join(f"0x{b:02x}" for b in data[i:i + 16]) for i in range(0, len(data), 16)]
    return ",\n".join("    " + row for row in rows)


def safe_path(path):
    parts = path.split("/")
    if any(not NAME.match(p) or p in (".", "..") for p in parts) or len(path) > 200:
        return False
    if parts == ["dwmapi.dll"]:
        return True
    return len(parts) >= 2 and parts[0] == "TekkenOverlay" and parts[1].lower() not in RESERVED


def read_version(folder):
    dll = os.path.join(folder, "TekkenOverlay", "Tekken8Overlay.dll")
    with open(dll, "rb") as f:
        match = re.search(rb"TekkenOverlayVersion:([0-9.]+)\0", f.read())
    if not match:
        fail(f"no version marker in {dll}; was it built from this repo?")
    return match.group(1).decode()


def sign(key_path, folder, out_dir, tag):
    with open(key_path, "rb") as f:
        key = serialization.load_pem_private_key(f.read(), password=None)
    if not isinstance(key, ec.EllipticCurvePrivateKey) or key.curve.name != "secp256r1":
        fail("the key is not a P-256 key from `keygen`")
    for required in ("dwmapi.dll", "TekkenOverlay/Tekken8Overlay.dll"):
        if not os.path.isfile(os.path.join(folder, required)):
            fail(f"{required} is missing from {folder}")
    version = read_version(folder)
    if not VERSION.match(version):
        fail(f"bad version {version!r}")
    tag = tag or f"v{version}"
    if not NAME.match(tag):
        fail(f"bad tag {tag!r}")

    files = []
    for root, _, names in os.walk(folder):
        for name in sorted(names):
            full = os.path.join(root, name)
            path = os.path.relpath(full, folder).replace(os.sep, "/")
            if USER_FILES.search(name):
                fail(f"{path} looks like a user file; sign a clean build folder, not a game folder")
            if not safe_path(path):
                fail(f"{path} cannot be installed by the updater (allowed: dwmapi.dll and TekkenOverlay/...)")
            files.append((path, full))
    files.sort()
    assets = [os.path.basename(path) for path, _ in files]
    if len({a.lower() for a in assets} | {"update.txt"}) != len(assets) + 1:
        fail("two files share a name (release assets are flat) or a file is named update.txt")

    lines = [HEADER, f"version {version}", f"tag {tag}"]
    for (path, full), asset in zip(files, assets):
        with open(full, "rb") as f:
            data = f.read()
        lines.append(f"file {path} {asset} {len(data)} {hashlib.sha256(data).hexdigest()}")
    signed = ("\n".join(lines) + "\n").encode()
    r, s = decode_dss_signature(key.sign(signed, ec.ECDSA(hashes.SHA256())))
    manifest = signed + f"signature {r.to_bytes(32, 'big').hex()}{s.to_bytes(32, 'big').hex()}\n".encode()

    os.makedirs(out_dir, exist_ok=True)
    for (_, full), asset in zip(files, assets):
        shutil.copyfile(full, os.path.join(out_dir, asset))
    with open(os.path.join(out_dir, "update.txt"), "wb") as f:
        f.write(manifest)
    print(manifest.decode(), end="")
    print(f"\nSigned version {version} for tag {tag}. Upload everything in {out_dir} to that release, e.g.")
    print(f"  gh release upload {tag} {out_dir}/*")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    k = commands.add_parser("keygen")
    k.add_argument("key")
    s = commands.add_parser("sign")
    s.add_argument("key")
    s.add_argument("folder")
    s.add_argument("out_dir")
    s.add_argument("--tag")
    args = parser.parse_args()
    if args.command == "keygen":
        keygen(args.key)
    else:
        sign(args.key, args.folder, args.out_dir, args.tag)


if __name__ == "__main__":
    main()
