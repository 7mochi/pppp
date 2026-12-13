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
              gcc
              gnumake
              clang-tools
              ruff
              dotnet-sdk_10
              cargo
              uv
              rustc
              nixfmt-rfc-style
              pre-commit
              bump-my-version
              (python3.withPackages (
                ps: with ps; [
                  jinja2
                  mypy
                  pytest
                  ctypesgen
                  hatchling
                ]
              ))
            ]
            ++ pkgs.lib.optionals (pkgs.stdenv.hostPlatform.isLinux || pkgs.stdenv.hostPlatform.isAarch64) [
              (pkgs.callPackage ./packages/clangsharp-generator/package.nix { })
              pkgs.libclang.lib
            ];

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
            pkgs.gnumake
            pkgs.pkg-config
          ];

          shellHook = ''
            echo "pp++ / macOS"
            just --list --group macos
          '';
        };
      };
    };
}
