# PPPP numerical accuracy audit

Use `accuracy_audit.py` from the optimized source tree with Python 3.11 or newer.
The reference is the **unmodified** PPPP source archive at revision
`89969b19fcf241899a76512cbe9ba9c4996bc4cc` (the original `pppp-master.zip`
used for these patches). Extract it into a separate directory. Do not apply
optimization patches to that directory.

The audit compares all fields exposed by the Python difficulty, timed difficulty,
strain and performance result dataclasses. It exercises all 131 difficulty fixture
rows, all 55 performance fixture rows, 75 resource-map/mod cases and 42 generated
short-map edge cases. The performance inputs follow the score construction in
`tests/test_parity_performance.cpp`; where the map's native ruleset matches the
requested ruleset, both supplied-attribute and recalculated-attribute performance
are captured. An optional `--map` adds a No Mod test for a real map; repeat the
argument to add more maps. These are regression comparisons with original PPPP,
not independent proof of correctness against the osu!lazer implementation.

The tool checks the path of the actual loaded DLL, fingerprints library bytes and
fixture/map bytes, and rejects comparisons with different inputs. Separate
processes ensure that the library and dispatch settings are not reused between
captures. Use the conventional filename `pppp_c.dll` (Windows) or
`libpppp_c.so` (Linux) in separate directories. The Python process architecture
must match the native DLL. `.json.gz` capture files are compressed with the
Python standard library; no third-party packages are necessary. Both the original
and optimized libraries use the same current Python binding for the comparisons.

## Windows: first compare MSVC x64 against MSVC x64

Use the actual extracted original directory in `$original`. Run each build in its
own source directory; the example assumes a PowerShell terminal at the optimized
source root. Use the same MSVC toolchain version for both. These commands have
not been executed on Windows by the patch author.

```powershell
$original = "C:\path\to\original\pppp-master"
$optimized = $PWD.Path
$map = "C:\path\to\your\marathon.osu"

Push-Location $original
xmake f -c -y -m release -a x64 --pppp_build_tests=n --pppp_isa=scalar
xmake build -r pppp_c
Pop-Location

xmake f -c -y -m release -a x64 --pppp_build_tests=n --pppp_isa=auto
xmake build -r pppp_c
```

Stop if either build fails. The original build does not have the new baseline
or legacy options. Run each capture from the optimized root:

```powershell
$env:PPPP_LIBRARY = "$original\build\windows\x64\release\pppp_c.dll"
$env:FOSU_BACKEND = "scalar"
$env:PPPP_MATH_ISA = "scalar"
$env:PPPP_HARMONIC_ISA = "scalar"
$env:PPPP_LOGISTIC_REUSE = "0"
Remove-Item Env:PPPP_TIMED_PROFILE -ErrorAction SilentlyContinue
python tools/accuracy_audit.py capture audit-124-original-x64.json.gz --map "$map"

$env:PPPP_LIBRARY = "$optimized\build\windows\x64\release\pppp_c.dll"
$env:FOSU_BACKEND = "avx2"
$env:PPPP_MATH_ISA = "avx"
$env:PPPP_HARMONIC_ISA = "avx"
$env:PPPP_LOGISTIC_REUSE = "1"
$env:PPPP_TIMED_PROFILE = "$optimized\audit-124-optimized-x64.profile.txt"
python tools/accuracy_audit.py capture audit-124-optimized-x64.json.gz --map "$map"
python tools/accuracy_audit.py compare audit-124-original-x64.json.gz audit-124-optimized-x64.json.gz audit-124-report-x64.json
```

Use a fresh profile filename for each new capture (the native profiler appends).
A nonzero exit status from `capture` means at least one case failed to execute.
A nonzero status from `compare` means at least one field or structure differs;
this is not automatically evidence of a mathematical bug, and it is not ignored.
Matching NaNs count separately; NaN payloads are not compared by JSON. A change
from NaN to finite, infinity sign changes, optional value changes, discrete
counts, array lengths, and signed zero changes all trigger a difference.
The JSON report gives examples, difference counts per field, maximum absolute
and relative difference (relative to the reference; infinity if reference is
zero and candidate is nonzero), and maximum ULP distance of finite doubles.
No tolerance is used to turn mismatches into passes. Profile output is needed
to verify the actual math dispatch rather than just the requested settings.

## Other compiler and architecture combinations

After the x64 comparison, repeat with `-a x86` in both build commands and use
`--pppp_x86_baseline=sse2` in the optimized build only. Use `py -3.13-32` in
place of `python` for the capture commands, change DLL paths to
`build\windows\x86\release`, and use different capture/report/profile filenames.
The original MSVC x86 build explicitly requests SSE2. Compare the original and
optimized MSVC x86 SSE2 captures first. For the optimized build, test the scalar
logistic kernel with AVX harmonic and prefix reuse enabled, as well as a scalar
reference configuration. For direct comparison, use identical maps and mods.

The optimized MSVC x87 and legacy MinGW x87 builds can be captured with the same
script, but the original source does not have the same legacy build flags or
runtime-dispatched kernels. A same-toolchain x87 reference requires a separate,
reviewed compatibility-only build of the original source; do not describe a
cross-toolchain comparison as a same-environment regression test. Use the
optimized MinGW build in `build\mingw\i386\release\pppp_c.dll` with 32-bit
Python, scalar parser, and reuse disabled. Compare different ISA settings
within that build, then compare across architectures as a diagnostic.

Keep the original and optimized captures for investigation; reports alone do
not contain every value. Do not ship an optimization that produces unexplained
incorrect results. Neither the audit nor a matching hash establishes legacy
Windows runtime compatibility; keep using the PE audit and native smoke test.

After the tests, restore the experimental settings:

```powershell
$env:PPPP_MATH_ISA = "auto"
$env:PPPP_HARMONIC_ISA = "auto"
$env:PPPP_LOGISTIC_REUSE = "0"
$env:FOSU_BACKEND = "auto"
Remove-Item Env:PPPP_TIMED_PROFILE -ErrorAction SilentlyContinue
Remove-Item Env:PPPP_LIBRARY -ErrorAction SilentlyContinue
```
