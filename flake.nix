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
              # Native libs for the built-in graphics (SDL2) and sound (rodio ->
              # cpal -> ALSA) so `cargo build`/`cargo run` produce the playable game.
              pkg-config
              SDL2
              alsa-lib
            ];

            shellHook = ''
              echo "qmajik dev shell: run ./tools/mz_extract.py, ndisasm, r2, ghidra, dosbox, or xdotool"
              echo "build the game: cargo run   (headless tests: cargo test --no-default-features)"
            '';
          };
        }
      );
    };
}
