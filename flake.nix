{
  description = "qmajik reverse-engineering and Rust port workspace";

  # /etc/nixos overrides this with its own nixpkgs (one Rust and C toolchain
  # for every app it installs).
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  # The original game's files, which the port embeds. They aren't in this
  # repository (not ours to publish): this is Ben's local copy; elsewhere,
  # --override-input game path:/your/copy/of/the/game.
  inputs.game = {
    url = "path:/home/ben/src/qmajik/original/game/qmajik";
    flake = false;
  };

  outputs = inputs@{ self, nixpkgs, game }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = f: nixpkgs.lib.genAttrs [ "x86_64-linux" ] (system: f { pkgs = import nixpkgs { inherit system; }; });
      forAll = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      packages = forAll (pkgs:
        let
          cargoDeps = pkgs.rustPlatform.importCargoLock { lockFile = ./Cargo.lock; allowBuiltinFetchGit = true; };
          src = pkgs.lib.cleanSourceWith {
            src = ./.;
            filter = path: type: !(type == "directory" && baseNameOf path == "target") && baseNameOf path != "result";
          };
          persistentCargo = name: cargoArgs: ''
            runHook preBuild
            workDir=$TMPDIR/cargo-nix
            if [ -w /var/tmp/cargo-nix ]; then
              workDir=/var/tmp/cargo-nix/${name}
            fi
            # The store vendor copy only changes with Cargo.lock; the per-build
            # copy gets new mtimes, which would rebuild every dependency.
            # A fixed path for the vendored crates (a symlink, set under the lock
            # below): cargo fingerprints each dependency by its path, so a new
            # vendor folder in the store (any Cargo.lock change) rebuilt them all.
            sed -i "s|^directory = .*|directory = \"$workDir/vendor\"|" "$NIX_BUILD_TOP/.cargo/config.toml"
            (
              # Writable by everyone: each build may run as a different nixbld
              # user. Kept to this subshell so the outputs get normal modes.
              umask 000
              mkdir -p "$workDir/src" "$workDir/target"
              touch "$workDir"
              # One build at a time in this directory: devloop's builds of the
              # working tree (home-services devloop/nix-dev-build) run these
              # same steps, and two syncs into src/ would mix their files.
              exec {lock}>>"$workDir/.lock"
              flock "$lock"
              ln -sfn ${cargoDeps} "$workDir/vendor.new" && mv -fT "$workDir/vendor.new" "$workDir/vendor"
              # Nix seeds GCC with the output's hash (-frandom-seed), which
              # differs per commit and in devloop's builds; bindgen reruns on
              # any change to its clang flags, and everything above it with
              # it. A fixed seed keeps builds deterministic and reusable.
              for v in $(env | sed -n 's/^\([A-Za-z_][A-Za-z0-9_]*\)=.*-frandom-seed=.*/\1/p'); do
                case ''${!v} in *-frandom-seed=*)
                  export "$v=$(sed 's/-frandom-seed=[^ ]*/-frandom-seed=${name}/g' <<<"''${!v}")" ;;
                esac
              done
              # Only rewrite files whose content changed (cargo checks mtimes).
              rsync -rc --no-times --no-perms --chmod=a+rwX --delete ./ "$workDir/src/"
              # mold links several times faster than the default linker.
              export RUSTFLAGS="''${RUSTFLAGS:-} -C link-arg=-fuse-ld=mold"
              # The linker wrapper rejects output paths outside the build dir.
              export NIX_ENFORCE_PURITY=0
              cd "$workDir/src"
              # cxx-qt copies its QML exports with fs::copy, which also
              # chmods the destination: that fails on a file left by another
              # nixbld user. The exports are regenerated every build anyway.
              rm -rf "$workDir/target/cxxqt"
              # Build scripts that copy files out of the read-only store
              # (fs::copy keeps the mode): libsqlite3-sys its bindings,
              # libssh2-sys and lzfse-sys their headers. A copy left by
              # another nixbld user is read-only to this one and the script
              # panics (lzfse.h, 2026-11-25). Any build-script run whose out/
              # holds a file this user can't write goes, fingerprint
              # included: with only out/ removed cargo still thinks the
              # script ran and the crate then fails to find its outputs.
              for d in "$workDir"/target/*/build/*; do
                [ -d "$d/out" ] || continue
                if [ -n "$(find "$d/out" -type f ! -writable -print -quit 2>/dev/null)" ]; then
                  rm -rf "$d" "$(dirname "$(dirname "$d")")/.fingerprint/$(basename "$d")"
                  continue
                fi
              done
              # fs::copy also chmods its destination, which only the owner
              # may: a writable file another nixbld user left in a build
              # script's out/ still fails (tree-sitter's stdlib-symbols.txt,
              # 2026-11-30). Copy such files over themselves (mode and times
              # kept) so this user owns them; cheaper than rerunning scripts.
              find "$workDir"/target -path '*/build/*/out/*' -type f ! -user "$(id -u)" -print0 2>/dev/null |
                while IFS= read -r -d "" f; do
                  cp -p "$f" "$f.own" 2>/dev/null && mv -f "$f.own" "$f" || rm -f "$f.own"
                done
              # A build script that copies a read-only file out of the store
              # (libsqlite3-sys's bindgen.rs) leaves a read-only copy, and its next
              # run can't copy over it: make such files writable first.
              find "$workDir"/target -path '*/build/*/out/*' -type f -user "$(id -u)" ! -perm -u+w \
                -exec chmod a+rwX {} + 2>/dev/null || true
              # The dev profile for incremental builds, but optimized as for
              # everyday use (it's the installed app): -O3, no debug info, no
              # debug assertions or overflow checks, whatever Cargo.toml's
              # dev profile says (it's for quick test builds).
              CARGO_PROFILE_DEV_OPT_LEVEL=3 CARGO_PROFILE_DEV_DEBUG=false \
              CARGO_PROFILE_DEV_DEBUG_ASSERTIONS=false CARGO_PROFILE_DEV_OVERFLOW_CHECKS=false \
              CARGO_HOME="$NIX_BUILD_TOP/.cargo" CARGO_TARGET_DIR="$workDir/target" \
                cargo build ${cargoArgs} --offline --locked -j "$NIX_BUILD_CORES"
              find "$workDir/target" -mindepth 1 -user "$(id -u)" ! -perm -o+w -exec chmod a+rwX {} + 2>/dev/null || true
            )
            ln -sfn "$workDir/target" target
            runHook postBuild
          '';
          pkg = pkgs.rustPlatform.buildRustPackage {
            pname = "qmajik";
            version = "0.1.0";
            inherit src cargoDeps;
            # The game's files (ignored by git, so neither in the flake's
            # source nor in devloop's copy of the working tree).
            postPatch = ''
              mkdir -p original/game
              rm -rf original/game/qmajik
              cp -r --no-preserve=mode ${game} original/game/qmajik
            '';
            nativeBuildInputs = [ pkgs.rsync pkgs.mold pkgs.flock pkgs.makeWrapper pkgs.pkg-config ];
            buildInputs = [ pkgs.SDL2 ];
            preBuild = '''';
            # The dev profile (optimized, incremental). devloop runs these
            # same steps on the working tree at every save, in the same
            # directory, so the system's build of a commit compiles nothing.
            buildPhase = persistentCargo "qmajik" "--profile dev -p qmajik --bin qmajik";
            installPhase = ''
              runHook preInstall
              install -Dm755 target/debug/qmajik $out/bin/qmajik
              runHook postInstall
            '';
            doCheck = false;
            postFixup = '''';
            meta.mainProgram = "qmajik";
          };
        in
        { default = pkg; qmajik = pkg; });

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
