# Legacy Windows builds

Use a GCC/MinGW toolchain whose CRT, C++ runtime, thread runtime and CPU baseline
already support the target OS. For example, MinGW Lite's `32_486-msvcrt_win98`
and `64-msvcrt_ws2003` profiles (prefer an emulated TLS build for dynamically
loaded DLLs on pre-Vista systems). Generic modern MinGW/MSVC toolchains do not
become compatible just by setting these PE versions.

With the matching toolchain extracted, configure separately for each architecture
(adjust the paths to match your installation):

```powershell
xmake f -c -y -p mingw -a i386 -m release --mingw="C:\toolchains\win98" --pppp_legacy_windows=y --pppp_x86_baseline=x87 --pppp_isa=scalar --pppp_build_tests=n
xmake build -r pppp_c

xmake f -c -y -p mingw -a x86_64 -m release --mingw="C:\toolchains\ws2003" --pppp_legacy_windows=y --pppp_build_tests=n
xmake build -r pppp_c
```

The legacy option sets the subsystem and OS header versions to 4.0 (x86) or
5.2 (x64) and requests static GCC/C++ runtime linkage. Use an emulated TLS
branch (for example MinGW Lite `16+emutls`), because the C API's per-thread
error state must work when a DLL is loaded explicitly on pre-Vista Windows.

### Runtime requirements

The xmake `auto` build provides SSE2 and SSSE3 on x86/x64, AVX2 on x64 and
NEON on AArch64 where supported. The standalone fosu CMake build retains its
existing engine options. SSE2 parsing is an explicit benchmark option; a
missing or unsupported explicitly requested parser falls back to scalar.

On 32-bit Windows, SSE2/SSSE3 parsing and SSE2/AVX mathematics require
OS-reported SSE2 support. AVX also requires OS-enabled AVX state. AVX-512
mathematics is x64 only and requires OS-enabled ZMM state and the F, DQ, CD,
BW and VL extensions. The x87 baseline can use separate SIMD kernels when
supported; use `PPPP_MATH_ISA=scalar` and `PPPP_HARMONIC_ISA=scalar` to keep
scalar x87 paths. SIMD uses binary64 arithmetic and may round differently
from x87 extended precision. See [the accuracy audit](accuracy_audit.md).

### Verify the deployment

Copy `pppp_c.dll` and only the intended optional `fosu_engine_*.dll` files
into an empty directory. Do not mix architectures or toolchain versions.
On a modern host, run the PE audit (Python 3, no extra packages):

```powershell
python tools/legacy_pe_audit.py C:\deploy\pppp-x86 --arch x86 --minimum win2000
python tools/legacy_pe_audit.py C:\deploy\pppp-x86 --arch x86 --minimum win2000 --system-dir C:\reference\win2000-system32
```

The second command checks named and ordinal direct imports against DLLs copied
from the actual target OS (use the matching bitness and service pack). The
exit codes are 0 for no flagged items, 1 for failures, and 2 for items requiring
review, including native TLS, forwarded exports, delay imports or unverified
system imports. Native TLS metadata may exist even with emulated TLS; inspect
it and test explicit loading rather than treating its presence alone as proof
of failure. The audit does not resolve forwarder chains or dependencies of
system DLLs, disassemble code, or guarantee runtime compatibility.

Build the standalone C smoke test with the **same legacy toolchain**, not a
modern MSVC CRT. Run these commands from the source root on the build host
(adjust the toolchain path; use the x64 compiler and version 5.2 for x64):

```powershell
& "C:\toolchains\win98\bin\gcc.exe" -std=c89 -O2 -march=i586 -mno-mmx -mno-sse -mno-sse2 -mfpmath=387 -Iinclude -static "-Wl,--subsystem,console:4.0" "-Wl,--major-os-version,4" "-Wl,--minor-os-version,0" tools/legacy_smoke.c -o legacy_smoke.exe
```

Copy the executable to the clean deployment directory. On the target Windows
machine, run in cmd.exe:

```bat
set PPPP_MATH_ISA=scalar
set PPPP_HARMONIC_ISA=scalar
set PPPP_LOGISTIC_REUSE=0
set FOSU_BACKEND=scalar
legacy_smoke.exe .\pppp_c.dll scalar
legacy_smoke.exe .\pppp_c.dll scalar C:\maps\test.osu
```

The test uses LoadLibrary/GetProcAddress, checks per-thread error isolation
(including a thread created before loading), parses text and an optional
beatmap file, calculates difficulty and timed results, and unloads the DLL.
Start with an ASCII path; the Windows command line is not necessarily UTF-8.
Win9x file paths must be representable in the system ANSI code page.

On SSE2-capable hardware with OS support, repeat with `PPPP_MATH_ISA=sse2` and
`PPPP_HARMONIC_ISA=sse2`. Test optional parser engines only if built and present;
requesting an absent or unsupported engine should select scalar. For example,
a scalar-only deployment should still pass `legacy_smoke.exe .\pppp_c.dll scalar`
when `FOSU_BACKEND=ssse3`. Verify unsupported requests on actual old hardware,
not only on a modern processor. Test NT4/98 separately if targeting them.
No legacy runtime compatibility is guaranteed until these checks pass.
