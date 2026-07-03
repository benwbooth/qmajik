{
  description = "qmajik reverse-engineering and Rust port workspace";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs =
    { nixpkgs, ... }:
    let
      systems = [ "x86_64-linux" ];
      forAllSystems =
        f:
        nixpkgs.lib.genAttrs systems (
          system:
          f {
            pkgs = import nixpkgs { inherit system; };
          }
        );
    in
    {
      devShells = forAllSystems (
        { pkgs }:
        {
          default = pkgs.mkShell {
            packages = with pkgs; [
              binutils
              dosbox-staging
              ghidra
              imagemagick
              nasm
              python3
              radare2
              rustc
              cargo
              clippy
              rustfmt
              xdotool
            ];

            shellHook = ''
              echo "qmajik dev shell: run ./tools/mz_extract.py, ndisasm, r2, ghidra, dosbox, or xdotool"
            '';
          };
        }
      );
    };
}
