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

            RUST_SRC_PATH = "${pkgs.rustPlatform.rustLibSrc}";

            packages = with pkgs; [
              binutils
              curl
              dosbox-staging
              ghidra
              nasm
              mtools
              # Capstone drives the static call-graph and disassembly tools.
              (python3.withPackages (ps: [
                ps.capstone
              ]))
              p7zip
              radare2
              rustc
              cargo
              clippy
              rust-analyzer
              rustfmt
              unzip
              # SDL2 owns the direct Rust game's window, input, timing, and
              # speaker audio. wgpu presents through the system Vulkan loader.
              pkg-config
              SDL2
              alsa-lib
              vulkan-loader
            ];

            LD_LIBRARY_PATH = pkgs.lib.makeLibraryPath [ pkgs.vulkan-loader ]
              + ":/run/opengl-driver/lib";

            shellHook = ''
              echo "qmajik dev shell: cargo run --release -p qmajik" >&2
              echo "verification: cargo test --workspace" >&2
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
