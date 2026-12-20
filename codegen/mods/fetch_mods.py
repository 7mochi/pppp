#!/usr/bin/env python3
"""Rebuild mods.json from the C# reference.

The file is checked in and contains the mod definitions, settings and legacy
bits that gen_mods.py reads. This script requires dotnet.
"""

from __future__ import annotations

import os
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJECT = HERE.parent.parent
REFERENCE = PROJECT / "reference"
REFERENCE_CSPROJ = REFERENCE / "Reference.csproj"
REFERENCE_DLL = REFERENCE / "bin" / "Release" / "net10.0" / "Reference.dll"
OUT = HERE / "mods.json"


def main():
    subprocess.run(["dotnet", "build", str(REFERENCE_CSPROJ), "-c", "Release", "-v", "quiet"],
                   check=True)
    environment = dict(os.environ, DOTNET_ROLL_FORWARD="Major")
    out = subprocess.run(["dotnet", str(REFERENCE_DLL), "--mods"],
                         stdout=subprocess.PIPE, env=environment, check=True).stdout
    OUT.write_bytes(out)
    print("wrote %s (%d bytes)" % (OUT, len(out)))


if __name__ == "__main__":
    main()
