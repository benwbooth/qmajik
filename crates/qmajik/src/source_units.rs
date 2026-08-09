//! Authoritative mapping between recovered C translation units and native
//! Rust gameplay modules.
//!
//! Each entry is both documentation and a verification input. The port check
//! uses it to ensure that all linked C units still have a corresponding Rust
//! module and that future file moves do not silently remove translated logic.

/// A recovered C translation unit and its same-named Rust destination.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct SourceUnit {
    /// Basename of the checksum-preserving C translation unit.
    pub c_file: &'static str,
    /// Rust module that directly translates the unit's exported behavior.
    pub rust_module: &'static str,
}

/// The link order from `recomp/program.json`. Keeping this list in the Rust
/// crate makes missing or accidentally renamed modules machine-detectable.
pub const SOURCE_UNITS: [SourceUnit; 19] = [
    SourceUnit {
        c_file: "gameinit.c",
        rust_module: "gameinit",
    },
    SourceUnit {
        c_file: "mapall.c",
        rust_module: "mapall",
    },
    SourceUnit {
        c_file: "cellrm.c",
        rust_module: "cellrm",
    },
    SourceUnit {
        c_file: "worldsys.c",
        rust_module: "worldsys",
    },
    SourceUnit {
        c_file: "actorsys.c",
        rust_module: "actorsys",
    },
    SourceUnit {
        c_file: "menuall.c",
        rust_module: "menuall",
    },
    SourceUnit {
        c_file: "commands.c",
        rust_module: "commands",
    },
    SourceUnit {
        c_file: "itemcmd.c",
        rust_module: "itemcmd",
    },
    SourceUnit {
        c_file: "typeall.c",
        rust_module: "typeall",
    },
    SourceUnit {
        c_file: "statall.c",
        rust_module: "statall",
    },
    SourceUnit {
        c_file: "effacts.c",
        rust_module: "effacts",
    },
    SourceUnit {
        c_file: "navall.c",
        rust_module: "navall",
    },
    SourceUnit {
        c_file: "fightall.c",
        rust_module: "fightall",
    },
    SourceUnit {
        c_file: "itemall.c",
        rust_module: "itemall",
    },
    SourceUnit {
        c_file: "poolmem.c",
        rust_module: "poolmem",
    },
    SourceUnit {
        c_file: "parley.c",
        rust_module: "parley",
    },
    SourceUnit {
        c_file: "display.c",
        rust_module: "display",
    },
    SourceUnit {
        c_file: "statview.c",
        rust_module: "statview",
    },
    SourceUnit {
        c_file: "deitysys.c",
        rust_module: "deitysys",
    },
];

#[cfg(test)]
mod tests {
    use super::*;
    use std::collections::HashSet;

    #[test]
    fn c_files_and_rust_modules_are_unique() {
        let c_files: HashSet<_> = SOURCE_UNITS.iter().map(|unit| unit.c_file).collect();
        let rust_modules: HashSet<_> = SOURCE_UNITS.iter().map(|unit| unit.rust_module).collect();
        assert_eq!(c_files.len(), SOURCE_UNITS.len());
        assert_eq!(rust_modules.len(), SOURCE_UNITS.len());
    }
}
