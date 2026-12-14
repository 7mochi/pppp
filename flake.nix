{
  description = "pppp skeleton";

  inputs = {
    flake-parts.url = "github:hercules-ci/flake-parts";
    nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";
  };

  outputs =
    inputs@{ flake-parts, ... }:
    flake-parts.lib.mkFlake { inherit inputs; } {
      systems = [
        "x86_64-linux"
        "aarch64-linux"
        "aarch64-darwin"
      ];

      imports = [ ./nix/shells.nix ];

      perSystem =
        { system, ... }:
        {
          _module.args.pkgs = import inputs.nixpkgs { inherit system; };
        };
    };
}
