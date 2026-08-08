{
  description = "qmajik reverse-engineering and Rust port workspace";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs =
    inputs@{ nixpkgs, ... }:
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
            FLAKE_INPUTS = builtins.concatStringsSep ":" (
              map (input: input.outPath) (
                builtins.attrValues (builtins.removeAttrs inputs [ "self" ])
              )
            );

            packages = with pkgs; [
              binutils
              curl
              dosbox-staging
              ghidra
              imagemagick
              nasm
              mtools
              # capstone drives the static call-graph tool; unicorn is kept as
              # an independent oracle to differential-test the interpreter
              # against.
              (python3.withPackages (ps: [
                ps.capstone
                ps.unicorn
              ]))
              p7zip
              radare2
              rustc
              cargo
              clippy
              rustfmt
              unzip
              xdotool
              # Native libs for the built-in graphics (SDL2) and sound (rodio ->
              # cpal -> ALSA) so `cargo build`/`cargo run` produce the playable game.
              pkg-config
              SDL2
              sdl3
              alsa-lib
            ];

            shellHook = ''
              echo "qmajik dev shell: run ./tools/mz_extract.py, ndisasm, r2, ghidra, dosbox, or xdotool"
              echo "build the game: cargo run   (headless tests: cargo test --no-default-features)"
            '';
          };

          modern-c = pkgs.mkShell {
            packages = [
              pkgs.pkg-config
              pkgs.pkgsi686Linux.clang
              pkgs.pkgsi686Linux.sdl3
              pkgs.pkgsi686Linux.sdl3.dev
            ];

            QMAJIK_CC = "${pkgs.pkgsi686Linux.clang}/bin/clang";
            PKG_CONFIG_PATH =
              "${pkgs.pkgsi686Linux.sdl3.dev}/lib/pkgconfig";

            shellHook = ''
              echo "qmajik modern C shell: run tools/build_modern_c.sh"
            '';
          };

          modern64-c = pkgs.mkShell {
            packages = [
              pkgs.clang
              pkgs.pkg-config
              pkgs.sdl3
              pkgs.sdl3.dev
            ];

            QMAJIK_CC = "${pkgs.clang}/bin/clang";
            PKG_CONFIG_PATH = "${pkgs.sdl3.dev}/lib/pkgconfig";

            shellHook = ''
              echo "qmajik x86-64 C shell: run tools/build_modern64_c.sh"
            '';
          };
        }
      );
    };
}
