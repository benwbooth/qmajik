use std::env;

fn main() {
    println!("cargo:rerun-if-env-changed=PKG_CONFIG_PATH");

    if env::var("CARGO_CFG_TARGET_OS").as_deref() != Ok("linux") {
        return;
    }

    let sdl = pkg_config::Config::new()
        .cargo_metadata(false)
        .probe("sdl2")
        .expect("SDL2 is required to link the native Quik Majik executable");

    for directory in sdl.link_paths {
        println!(
            "cargo:rustc-link-arg-bin=qmajik-native-app=-Wl,-rpath,{}",
            directory.display()
        );
    }
}
