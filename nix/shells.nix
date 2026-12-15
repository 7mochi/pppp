{
  perSystem =
    { pkgs, ... }:
    {
      devShells = {
        default = pkgs.mkShell {
          packages =
            with pkgs;
            [
              just
              xmake
              cmake
              ninja
              gcc
              gnumake
              clang-tools
              doxygen
              ruff
              dotnet-sdk_10
              docfx
              cargo
              uv
              rustc
              go
              doc2go
              nixfmt-rfc-style
              pre-commit
              bump-my-version
              python3
            ]
            ++ pkgs.lib.optionals (pkgs.stdenv.hostPlatform.isLinux || pkgs.stdenv.hostPlatform.isAarch64) [
              (pkgs.callPackage ./packages/clangsharp-generator/package.nix { })
              pkgs.libclang.lib
            ];

          LD_LIBRARY_PATH = pkgs.lib.makeLibraryPath [ pkgs.stdenv.cc.cc.lib ];

          shellHook = ''
            echo "pp++"
            just --list
          '';
        };
      }
      // pkgs.lib.optionalAttrs pkgs.stdenv.hostPlatform.isLinux {
        legacyWindows = pkgs.mkShell {
          packages = [
            pkgs.just
            pkgs.xmake
            pkgs.cmake
            pkgs.ninja
            (import ./lib/win32-threads.nix {
              inherit pkgs;
              cross = pkgs.pkgsCross.mingw32;
            }).cc
            (import ./lib/win32-threads.nix {
              inherit pkgs;
              cross = pkgs.pkgsCross.mingwW64;
            }).cc
          ];

          shellHook = ''
            echo "pp++ / legacy Windows"
            just --list --group legacy-windows
          '';
        };

        # aarch64 cross build
        aarch64Cross = pkgs.mkShell {
          packages = [
            pkgs.just
            pkgs.xmake
            pkgs.cmake
            pkgs.ninja
            pkgs.gnumake
            pkgs.qemu
            pkgs.pkgsCross.aarch64-multiplatform.stdenv.cc
          ];

          shellHook = ''
            echo "pp++ / aarch64 cross"
            just --list --group aarch64
          '';
        };
      }
      // pkgs.lib.optionalAttrs pkgs.stdenv.hostPlatform.isDarwin {
        # Use the system Xcode toolchain
        macos = pkgs.mkShell {
          packages = [
            pkgs.just
            pkgs.xmake
            pkgs.cmake
            pkgs.ninja
            pkgs.gnumake
          ];

          shellHook = ''
            echo "pp++ / macOS"
            just --list --group macos
          '';
        };
      };
    };
}
