#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0

"""Stage the Dolby decoder inputs from an extracted SM-P613 stock vendor partition."""

import argparse
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

DECODER_LIBRARIES = (
    "libcodec2_soft_eac3dec.so",
    "libcodec2_soft_common.so",
    "libdeccfg.so",
    "libprofileparamstorage.so",
)
STAGEFRIGHT_STOCK = "libstagefright_foundation_vendor.so"
STAGEFRIGHT_PRIVATE = "libstagefright_foundation.so"


def check_library(path, soname):
    elf = subprocess.check_output(["readelf", "-h", "-dW", str(path)], text=True,
                                  env={"LC_ALL": "C", "PATH": "/usr/bin:/bin"})
    if not re.search(r"Machine:\s+AArch64\b", elf) or f"Library soname: [{soname}]" not in elf:
        raise ValueError(f"Expected AArch64 ELF with SONAME {soname}: {path}")


def stage(stock_vendor):
    lib64 = stock_vendor / "lib64"
    destination = Path(__file__).resolve().parent / "blobs"
    with tempfile.TemporaryDirectory(prefix="p613-dolby-") as directory:
        prepared = Path(directory)
        for name in DECODER_LIBRARIES:
            source = lib64 / name
            check_library(source, name)
            shutil.copyfile(source, prepared / name)

        # The original decoder's DT_NEEDED uses the unsuffixed name. Give the
        # private ABI-compatible copy that SONAME without changing its ELF layout.
        source = lib64 / STAGEFRIGHT_STOCK
        check_library(source, STAGEFRIGHT_STOCK)
        original = STAGEFRIGHT_STOCK.encode() + b"\0"
        replacement = (STAGEFRIGHT_PRIVATE.encode() + b"\0").ljust(len(original), b"\0")
        elf = source.read_bytes()
        if elf.count(original) != 1:
            raise ValueError(f"Expected one stock SONAME string in {source}")
        private = prepared / STAGEFRIGHT_PRIVATE
        private.write_bytes(elf.replace(original, replacement))
        check_library(private, STAGEFRIGHT_PRIVATE)

        destination.mkdir(exist_ok=True)
        for library in prepared.iterdir():
            shutil.copyfile(library, destination / library.name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock_vendor", type=Path, help="Path to the stock vendor partition root")
    args = parser.parse_args()
    try:
        stage(args.stock_vendor)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Could not stage Dolby libraries: {error}\n")


if __name__ == "__main__":
    main()
