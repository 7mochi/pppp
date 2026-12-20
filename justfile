# List recipes
default:
    @just --list

# Create the project Python environment
[group('python')]
venv:
    uv sync --project python --no-install-project --extra benchmarks --extra dev --extra tools

[private]
_check-mode mode:
    @case "{{mode}}" in debug|releasedbg|minsizerel|release) ;; *) echo "invalid mode: {{mode}} (expected debug, releasedbg, minsizerel or release)"; exit 1 ;; esac

[private]
_check-isa isa:
    @case "{{isa}}" in auto|scalar|sse2|ssse3|avx|avx2|avx512|neon) ;; *) echo "invalid isa: {{isa}} (expected auto, scalar, sse2, ssse3, avx, avx2, avx512 or neon)"; exit 1 ;; esac

[private]
_check-artifact artifact:
    @case "{{artifact}}" in core|python|csharp) ;; *) echo "invalid artifact: {{artifact}} (expected core, python or csharp)"; exit 1 ;; esac

[private]
_check-part part:
    @case "{{part}}" in patch|minor|major) ;; *) echo "invalid part: {{part}} (expected patch, minor or major)"; exit 1 ;; esac

[private]
_check-master:
    @test "$(git branch --show-current)" = master || { echo "error: bump must run on master"; exit 1; }

[private]
_check-clean:
    @test -z "$(git status --porcelain --untracked-files=no)" || { echo "error: tracked or staged changes must be committed first"; exit 1; }

# Configure for the host
[linux]
configure mode="debug" isa="auto": (_check-mode mode) (_check-isa isa)
    @isa={{isa}}; if [ "$isa" = auto ]; then unset isa; fi; xmake f -y -c -p linux -a x86_64 --toolchain=gcc -m {{mode}} --pppp_warnings_as_errors=y ${isa:+--pppp_isa=$isa}

[macos]
configure mode="debug" isa="auto": (_check-mode mode) (_check-isa isa)
    @command -v xcrun >/dev/null || { echo "Xcode command line tools not found, install them with: xcode-select --install"; exit 1; }
    xmake f -y -c -p macosx -m {{mode}} --pppp_warnings_as_errors=y

# Configure for Windows 2000 (32-bit)
[group('legacy-windows')]
configure-windows-2k mode="debug": (_check-mode mode)
    @command -v i686-w64-mingw32-gcc >/dev/null || { echo "i686-w64-mingw32-gcc not found; run: nix develop .#legacyWindows"; exit 1; }
    xmake f -y -c -p mingw -a i386 -m {{mode}} --pppp_warnings_as_errors=y --pppp_legacy_windows=y --pppp_x86_baseline=x87 --pppp_isa=scalar --mingw="$(dirname "$(dirname "$(command -v i686-w64-mingw32-gcc)")")"

# Configure for Windows XP x64 (64-bit)
[group('legacy-windows')]
configure-windows-xp-x64 mode="debug": (_check-mode mode)
    @command -v x86_64-w64-mingw32-gcc >/dev/null || { echo "x86_64-w64-mingw32-gcc not found; run: nix develop .#legacyWindows"; exit 1; }
    xmake f -y -c -p mingw -a x86_64 -m {{mode}} --pppp_warnings_as_errors=y --pppp_legacy_windows=y --mingw="$(dirname "$(dirname "$(command -v x86_64-w64-mingw32-gcc)")")"

# Configure for aarch64 cross (NEON)
[group('aarch64')]
configure-aarch64 mode="debug": (_check-mode mode)
    @command -v aarch64-unknown-linux-gnu-g++ >/dev/null || { echo "aarch64 cross compiler not found; run: nix develop .#aarch64Cross"; exit 1; }
    @bin=$(dirname "$(command -v aarch64-unknown-linux-gnu-g++)"); xmake f -y -c -p cross -a aarch64 --toolchain=cross --cross=aarch64-unknown-linux-gnu- --bin="$bin" -m {{mode}} --pppp_warnings_as_errors=y --pppp_isa=neon -o build/cross

# Build for the host
build mode="debug" isa="auto": (configure mode isa)
    xmake -y

# Build for Windows 2000 (32-bit)
[group('legacy-windows')]
build-windows-2k mode="debug": (configure-windows-2k mode)
    xmake -y

# Build for Windows XP x64 (64-bit)
[group('legacy-windows')]
build-windows-xp-x64 mode="debug": (configure-windows-xp-x64 mode)
    xmake -y

# Build the aarch64 test binary
[group('aarch64')]
build-aarch64 mode="debug": (configure-aarch64 mode)
    xmake -y pppp_tests

# Build the C++ benchmark binary
[group('benchmarks')]
build-cpp-benchmark mode="release": (build mode)
    @PPPP_LIB_DIR="$(dirname "$(find "$PWD/build" -type f -path '*{{mode}}/libpppp_c.*' ! -name '*.d' | head -1)")" xmake -P benchmarks/cpp -y

# Test on the host
test mode="debug" isa="auto": (build mode isa)
    xmake run pppp_tests
    xmake run pppp_capi_c_tests

# Test on Windows 2000
[group('legacy-windows')]
test-windows-2k mode="debug": (build-windows-2k mode)
    xmake run pppp_tests

# Test on Windows XP x64
[group('legacy-windows')]
test-windows-xp-x64 mode="debug": (build-windows-xp-x64 mode)
    xmake run pppp_tests

# Test on aarch64 under qemu-aarch64
[group('aarch64')]
test-aarch64 mode="debug": (build-aarch64 mode)
    @bin=$(find build/cross -type f -name pppp_tests | head -1); \
    sysroot=$(aarch64-unknown-linux-gnu-g++ -print-sysroot); \
    qemu-aarch64 -L "$sysroot" "$bin"

# Test the Python bindings
[group('python')]
test-python mode="debug": (build mode)
    uv run --project python --no-sync python -m pytest python/tests -q

# Build the C# bindings
[group('csharp')]
build-csharp:
    dotnet build csharp/Pppp.csproj

# Test the C# bindings
[group('csharp')]
test-csharp mode="debug": (build mode)
    dotnet test csharp/tests/Pppp.Tests.csproj -p:PpppBuildMode={{mode}}

# Test the Go bindings
[group('go')]
test-go mode="debug": (build mode)
    @PPPP_LIB_DIR="$(dirname "$(find "$PWD/build" -type f -path '*{{mode}}/libpppp_c.*' ! -name '*.d' | head -1)")" \
      CGO_CFLAGS="-I$PWD/include" CGO_LDFLAGS="-L$PPPP_LIB_DIR -Wl,-rpath,$PPPP_LIB_DIR" \
      go -C go test ./...

# Package the C# bindings
[group('csharp')]
pack-csharp mode="release": (build mode)
    dotnet pack csharp/Pppp.csproj -c Release -p:PpppBuildMode={{mode}}

# Package the Python wheel
[private]
pack-python-wheel mode="release": (build mode)
    uv build --project python --wheel --out-dir dist

# Package the Python source distribution
[private]
pack-python-sdist:
    uv build --project python --sdist --out-dir dist

# Package both Python distributions
[group('python')]
pack-python mode="release": (pack-python-wheel mode) pack-python-sdist

# Build for release and package both bindings
pack mode="release": (pack-csharp mode) (pack-python mode)

# Bump and tag a release
bump artifact part="patch": (_check-artifact artifact) (_check-part part) _check-master _check-clean
    bump-my-version bump --config-file .bumpversion/{{artifact}}.toml {{part}}
    @tag=$(git tag --points-at HEAD | grep -E '^(core|py|cs)-v' | head -1); \
      test -n "$tag" || { echo "error: bumpversion didn't create a release tag"; exit 1; }; \
      echo "Created $tag. Review it, then push:"; \
      echo "  git push origin HEAD $tag"

# Remove build outputs
clean:
    xmake clean

# Format the C++ sources
format:
    find include src tests benchmarks/cpp -type f \( -name '*.h' -o -name '*.cpp' \) -print0 | xargs -0 clang-format -i
    find include src tests benchmarks/cpp -type f -name '*.inl' -print0 | xargs -0 clang-format -i --sort-includes=false

# Format the Python sources
[group('python')]
format-python:
    ruff format python benchmarks

# Format the Go sources
[group('go')]
format-go:
    gofmt -l -w go

# Check the C++ formatting
check-format:
    find include src tests benchmarks/cpp -type f \( -name '*.h' -o -name '*.cpp' \) -print0 | xargs -0 clang-format --dry-run --Werror
    find include src tests benchmarks/cpp -type f -name '*.inl' -print0 | xargs -0 clang-format --dry-run --Werror --sort-includes=false

# Check the Python formatting
[group('python')]
check-python-format:
    ruff format --check python benchmarks

# Check the Go formatting
[group('go')]
check-go-format:
    test -z "$(gofmt -l go)"

# Compile every public header on its own
check-headers:
    xmake check_headers

# Run clang-tidy
check-tidy: configure
    xmake check clang.tidy

# Check Python types
[group('python')]
check-python:
    uv run --project python --no-sync python -m mypy --config-file python/pyproject.toml python/pppp benchmarks

# Run all checks
check: check-format check-python-format check-headers check-tidy check-python check-go-format

# Generate C++ documentation
[group('docs')]
docs-cpp:
    mkdir -p build/docs
    doxygen Doxyfile

# Generate Python documentation
[group('docs')]
docs-python: (build "debug")
    uv run --project python --no-sync pdoc python/pppp/*.py -o build/docs/python

# Generate C# documentation
[group('docs')]
docs-csharp:
    docfx csharp/docfx.json

# Generate Go documentation
[group('docs')]
docs-go:
    doc2go -C go -home github.com/7mochi/pppp/go -out ../build/docs/go ./...

# Generate documentation for all languages
[group('docs')]
docs: docs-cpp docs-python docs-csharp docs-go

# Rebuild mods.json from the C# reference
[group('codegen')]
fetch-mods:
    uv run --project python --no-sync python codegen/mods/fetch_mods.py

# Prepare the pinned ppy/osu pp-dev checkout used by the local reference
[group('codegen')]
fetch-local-osu-reference:
    @pin="$(sed -n 's|.*<UpstreamCommit>\([^<]*\)<.*|\1|p' reference/Reference.csproj)"; \
      upstream="reference/upstream"; \
      test -d "$upstream/.git" || git clone --filter=blob:none --no-checkout https://github.com/ppy/osu.git "$upstream" && \
      git -C "$upstream" fetch origin "$pin" && \
      git -C "$upstream" sparse-checkout set --cone osu.Game osu.Game.Rulesets.Osu osu.Game.Rulesets.Taiko osu.Game.Rulesets.Catch osu.Game.Rulesets.Mania CodeAnalysis && \
      git -C "$upstream" checkout "$pin"

# Regenerate the mods tables
[group('codegen')]
generate-mods:
    uv run --project python --no-sync python codegen/mods/gen_mods.py
    clang-format -i src/pppp/mods/generated_mods.h src/pppp/mods/generated_mods.cpp

# Regenerate parity.json from the C# reference
[group('codegen')]
generate-parity-tests:
    uv run --project python --no-sync python tests/parity/gen_parity.py

# Regenerate the Python ctypes bindings
[group('codegen')]
generate-python:
    uv run --project python --no-sync ctypesgen --no-embed-preamble -l pppp_c --strip-build-path "$PWD" --header-template /dev/null -I include -o python/pppp/_ctypes/_native.py include/pppp/capi.h

# Regenerate the C# P/Invoke bindings
[group('codegen')]
generate-csharp:
    # ClangSharp exits with the number of warnings
    # The visibility warnings from capi.h are expected
    @resource="$(clang -print-resource-dir)"; \
      ClangSharpPInvokeGenerator -f include/pppp/capi.h -I include -I "$resource/include" \
        -n Pppp -m Native -o csharp/Generated/Native.g.cs -l pppp_c -c codegen=compatible \
        -was "*=internal" -wu "*=System.Runtime.CompilerServices" \
        --resource-directory "$resource" || test -s csharp/Generated/Native.g.cs

# Run native benchmarks and normalize the JSON
[group('benchmarks')]
benchmarks:
    uv run --project python --no-sync python -m benchmarks.run_benchmarks

# Plot normalized benchmark JSON
[group('benchmarks')]
charts:
    uv run --project python --no-sync python -m benchmarks.plot_benchmarks
