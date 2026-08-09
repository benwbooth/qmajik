use qmajik_recomp::bgiovr::analyze_bgi_overlay;
use qmajik_recomp::bootstrap::bootstrap;
use qmajik_recomp::census::{census_manifest, census_program, ProgramCensusInput};
use qmajik_recomp::compiler::compile_turbo_c;
use qmajik_recomp::decompile::decompile_drafts;
use qmajik_recomp::executable::compare_executables;
use qmajik_recomp::formulations::score_formulations;
use qmajik_recomp::independent::{independent_build, recover_layout};
use qmajik_recomp::library::verify_library_module;
use qmajik_recomp::link::link_whole_program;
use qmajik_recomp::object::parse_omf_object;
use qmajik_recomp::rebuild::exact_rebuild;
use qmajik_recomp::source::check_source_manifest;
use qmajik_recomp::verify::{bless_manifest, verify_manifest, verify_manifest_reusing_object};
use qmajik_recomp::{extract_omf_library_module, fingerprint, parse_omf_library, Candidate};
use std::env;
use std::fs;
use std::path::PathBuf;

fn usage() -> ! {
    eprintln!("usage:");
    eprintln!("  qmajik-recomp fingerprint [--exe PATH] [--window N]");
    eprintln!("    --candidate LABEL=PATH --candidate LABEL=PATH [...]");
    eprintln!("  qmajik-recomp compile --toolchain PATH --source NAME.C");
    eprintln!("    [--dosbox PATH] [--flag TCC_FLAG] [...]");
    eprintln!("  qmajik-recomp object --input NAME.OBJ");
    eprintln!("  qmajik-recomp library-object --library FILE --module NAME");
    eprintln!("  qmajik-recomp library-verify --library FILE --module NAME");
    eprintln!("    --segment-base IMAGE_OFFSET [--exe PATH]");
    eprintln!("  qmajik-recomp bgiovr-map --library FILE --segment-base IMAGE_OFFSET");
    eprintln!("    [--exe PATH]");
    eprintln!("  qmajik-recomp verify --manifest FILE --toolchain PATH");
    eprintln!("    [--dosbox PATH] [--reuse-object]");
    eprintln!("  qmajik-recomp bless --manifest FILE --toolchain PATH");
    eprintln!("    [--dosbox PATH]");
    eprintln!("  qmajik-recomp formulations --manifest FILE");
    eprintln!("  qmajik-recomp census --manifest FILE");
    eprintln!("  qmajik-recomp census [--exe PATH] [--callgraph PATH]");
    eprintln!("    --library FILE [...] [--object FILE ...]");
    eprintln!("  qmajik-recomp decompile --manifest FILE --output DIRECTORY");
    eprintln!("    [--ghidra PATH] [--script FILE]");
    eprintln!("  qmajik-recomp source-check --manifest FILE --toolchain PATH");
    eprintln!("    [--dosbox PATH]");
    eprintln!("  qmajik-recomp link --manifest FILE --toolchain PATH --output DIRECTORY");
    eprintln!("    [--dosbox PATH] [--reuse-objects] [--normalize-symbols]");
    eprintln!("  qmajik-recomp rebuild --manifest FILE --toolchain PATH --output DIRECTORY");
    eprintln!("    [--dosbox PATH] [--reuse-objects]");
    eprintln!("  qmajik-recomp recover-layout --manifest FILE --output DIRECTORY");
    eprintln!("  qmajik-recomp independent-build --layout FILE --toolchain PATH --output FILE");
    eprintln!("    [--dosbox PATH] [--reuse-objects]");
    eprintln!("  qmajik-recomp exe-diff [--original PATH] --rebuilt PATH");
    eprintln!("  qmajik-recomp bootstrap --version 2.00|2.01");
    eprintln!("    [--manifest PATH] [--root PATH]");
    std::process::exit(2);
}

fn split_candidate(value: String) -> Result<(String, PathBuf), String> {
    let (label, path) = value
        .split_once('=')
        .ok_or("candidate must be LABEL=PATH")?;
    if label.is_empty() || path.is_empty() {
        return Err("candidate must be LABEL=PATH".into());
    }
    Ok((label.to_owned(), PathBuf::from(path)))
}

fn fingerprint_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut exe_path = PathBuf::from("original/game/qmajik/MAJIK.EXE");
    let mut width = 16usize;
    let mut raw_candidates = Vec::new();
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--exe" => exe_path = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--window" => {
                width = args
                    .next()
                    .unwrap_or_else(|| usage())
                    .parse()
                    .map_err(|_| "--window must be an integer")?
            }
            "--candidate" => {
                raw_candidates.push(split_candidate(args.next().unwrap_or_else(|| usage()))?)
            }
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }

    let exe = fs::read(&exe_path)
        .map_err(|error| format!("cannot read {}: {error}", exe_path.display()))?;
    let candidates: Result<Vec<_>, String> = raw_candidates
        .into_iter()
        .map(|(label, path)| {
            let bytes = fs::read(&path)
                .map_err(|error| format!("cannot read {}: {error}", path.display()))?;
            let modules = parse_omf_library(&bytes)
                .map_err(|error| format!("cannot parse {}: {error}", path.display()))?;
            Ok(Candidate {
                label,
                path: path.display().to_string(),
                bytes,
                modules,
            })
        })
        .collect();
    let report = fingerprint(exe_path.display().to_string(), &exe, &candidates?, width)?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn compile_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut toolchain = None;
    let mut source = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    let mut flags = Vec::new();
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--source" => source = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--flag" => flags.push(args.next().unwrap_or_else(|| usage())),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let result = compile_turbo_c(
        &dosbox,
        toolchain.as_deref().unwrap_or_else(|| usage()),
        source.as_deref().unwrap_or_else(|| usage()),
        &flags,
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&result)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn object_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut input = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--input" => input = args.next().map(PathBuf::from),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let input = input.unwrap_or_else(|| usage());
    let bytes =
        fs::read(&input).map_err(|error| format!("cannot read {}: {error}", input.display()))?;
    let object = parse_omf_object(&bytes)
        .map_err(|error| format!("cannot parse {}: {error}", input.display()))?;
    println!(
        "{}",
        serde_json::to_string_pretty(&object)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn library_object_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut library = None;
    let mut module = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--library" => library = args.next().map(PathBuf::from),
            "--module" => module = args.next(),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let library = library.unwrap_or_else(|| usage());
    let bytes = fs::read(&library)
        .map_err(|error| format!("cannot read {}: {error}", library.display()))?;
    let module_bytes =
        extract_omf_library_module(&bytes, module.as_deref().unwrap_or_else(|| usage()))?;
    let object = parse_omf_object(&module_bytes)?;
    println!(
        "{}",
        serde_json::to_string_pretty(&object)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn parse_offset(value: &str) -> Result<usize, String> {
    if let Some(hex) = value
        .strip_prefix("0x")
        .or_else(|| value.strip_prefix("0X"))
    {
        usize::from_str_radix(hex, 16).map_err(|_| format!("invalid hexadecimal offset: {value}"))
    } else {
        value
            .parse()
            .map_err(|_| format!("invalid decimal offset: {value}"))
    }
}

fn library_verify_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut library = None;
    let mut module = None;
    let mut executable = PathBuf::from("original/game/qmajik/MAJIK.EXE");
    let mut segment_base = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--library" => library = args.next().map(PathBuf::from),
            "--module" => module = args.next(),
            "--exe" => executable = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--segment-base" => {
                segment_base = Some(parse_offset(&args.next().unwrap_or_else(|| usage()))?)
            }
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = verify_library_module(
        library.as_deref().unwrap_or_else(|| usage()),
        module.as_deref().unwrap_or_else(|| usage()),
        &executable,
        segment_base.unwrap_or_else(|| usage()),
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    if !report.all_verified {
        return Err("one or more archived library publics failed verification".into());
    }
    Ok(())
}

fn bgiovr_map_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut library = None;
    let mut executable = PathBuf::from("original/game/qmajik/MAJIK.EXE");
    let mut segment_base = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--library" => library = args.next().map(PathBuf::from),
            "--exe" => executable = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--segment-base" => {
                segment_base = Some(parse_offset(&args.next().unwrap_or_else(|| usage()))?)
            }
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = analyze_bgi_overlay(
        library.as_deref().unwrap_or_else(|| usage()),
        "BGIOVR",
        &executable,
        segment_base.unwrap_or_else(|| usage()),
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    if !report.archive_executable_exact {
        return Err("archived BGIOVR does not match the executable at this base".into());
    }
    Ok(())
}

fn verify_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut toolchain = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    let mut reuse_object = false;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--reuse-object" => reuse_object = true,
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let manifest = manifest.as_deref().unwrap_or_else(|| usage());
    let report = if reuse_object {
        verify_manifest_reusing_object(manifest)?
    } else {
        verify_manifest(
            &dosbox,
            toolchain.as_deref().unwrap_or_else(|| usage()),
            manifest,
        )?
    };
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    if !report.all_verified {
        return Err("one or more functions failed verification".into());
    }
    Ok(())
}

fn bless_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut toolchain = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = bless_manifest(
        &dosbox,
        toolchain.as_deref().unwrap_or_else(|| usage()),
        manifest.as_deref().unwrap_or_else(|| usage()),
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn bootstrap_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut version = None;
    let mut manifest = PathBuf::from("recomp/toolchain-sources.json");
    let mut root = PathBuf::from("recomp/toolchains");
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--version" => version = args.next(),
            "--manifest" => manifest = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--root" => root = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = bootstrap(
        &manifest,
        &root,
        version.as_deref().unwrap_or_else(|| usage()),
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn formulations_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = score_formulations(manifest.as_deref().unwrap_or_else(|| usage()))?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn census_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut executable = PathBuf::from("original/game/qmajik/MAJIK.EXE");
    let mut callgraph = PathBuf::from("analysis/callgraph.json");
    let mut libraries = Vec::new();
    let mut objects = Vec::new();
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--exe" => executable = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--callgraph" => callgraph = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--library" => {
                libraries.push(args.next().map(PathBuf::from).unwrap_or_else(|| usage()))
            }
            "--object" => objects.push(args.next().map(PathBuf::from).unwrap_or_else(|| usage())),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    if let Some(manifest) = manifest {
        if !libraries.is_empty() || !objects.is_empty() {
            return Err("--manifest cannot be combined with --library or --object".into());
        }
        let report = census_manifest(&manifest)?;
        println!(
            "{}",
            serde_json::to_string_pretty(&report)
                .map_err(|error| format!("cannot encode report: {error}"))?
        );
        return Ok(());
    }
    if libraries.is_empty() && objects.is_empty() {
        return Err("census requires at least one --library or --object".into());
    }
    let report = census_program(ProgramCensusInput {
        executable_path: &executable,
        callgraph_path: &callgraph,
        libraries: &libraries,
        objects: &objects,
        code_image_end: None,
        module_base_overrides: &[],
        source_units: &[],
        required_entrypoints: &[],
    })?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn decompile_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut output = None;
    let mut ghidra = PathBuf::from("ghidra-analyzeHeadless");
    let mut script = PathBuf::from("recomp/ghidra/ExportTurboCDrafts.java");
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--output" => output = args.next().map(PathBuf::from),
            "--ghidra" => ghidra = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--script" => script = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = decompile_drafts(
        manifest.as_deref().unwrap_or_else(|| usage()),
        &ghidra,
        &script,
        output.as_deref().unwrap_or_else(|| usage()),
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn source_check_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut toolchain = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = check_source_manifest(
        manifest.as_deref().unwrap_or_else(|| usage()),
        toolchain.as_deref().unwrap_or_else(|| usage()),
        &dosbox,
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn link_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut toolchain = None;
    let mut output = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    let mut reuse_objects = false;
    let mut normalize_symbols = false;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--output" => output = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--reuse-objects" => reuse_objects = true,
            "--normalize-symbols" => normalize_symbols = true,
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = link_whole_program(
        manifest.as_deref().unwrap_or_else(|| usage()),
        toolchain.as_deref().unwrap_or_else(|| usage()),
        &dosbox,
        output.as_deref().unwrap_or_else(|| usage()),
        reuse_objects,
        normalize_symbols,
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    if report.linker_reported_errors || !report.executable_exists {
        return Err("whole-program link did not produce a clean executable".into());
    }
    Ok(())
}

fn executable_diff_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut original = PathBuf::from("original/game/qmajik/MAJIK.EXE");
    let mut rebuilt = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--original" => original = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--rebuilt" => rebuilt = args.next().map(PathBuf::from),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = compare_executables(&original, rebuilt.as_deref().unwrap_or_else(|| usage()))?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    if !report.exact {
        return Err("rebuilt executable is not byte-identical to the original".into());
    }
    Ok(())
}

fn rebuild_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut toolchain = None;
    let mut output = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    let mut reuse_objects = false;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--output" => output = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--reuse-objects" => reuse_objects = true,
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = exact_rebuild(
        manifest.as_deref().unwrap_or_else(|| usage()),
        toolchain.as_deref().unwrap_or_else(|| usage()),
        &dosbox,
        output.as_deref().unwrap_or_else(|| usage()),
        reuse_objects,
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn recover_layout_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut manifest = None;
    let mut output = None;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--manifest" => manifest = args.next().map(PathBuf::from),
            "--output" => output = args.next().map(PathBuf::from),
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = recover_layout(
        manifest.as_deref().unwrap_or_else(|| usage()),
        output.as_deref().unwrap_or_else(|| usage()),
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn independent_build_command(mut args: impl Iterator<Item = String>) -> Result<(), String> {
    let mut layout = None;
    let mut toolchain = None;
    let mut output = None;
    let mut dosbox = PathBuf::from("dosbox-staging");
    let mut reuse_objects = false;
    while let Some(argument) = args.next() {
        match argument.as_str() {
            "--layout" => layout = args.next().map(PathBuf::from),
            "--toolchain" => toolchain = args.next().map(PathBuf::from),
            "--output" => output = args.next().map(PathBuf::from),
            "--dosbox" => dosbox = args.next().map(PathBuf::from).unwrap_or_else(|| usage()),
            "--reuse-objects" => reuse_objects = true,
            _ => return Err(format!("unknown argument: {argument}")),
        }
    }
    let report = independent_build(
        layout.as_deref().unwrap_or_else(|| usage()),
        toolchain.as_deref().unwrap_or_else(|| usage()),
        &dosbox,
        output.as_deref().unwrap_or_else(|| usage()),
        reuse_objects,
    )?;
    println!(
        "{}",
        serde_json::to_string_pretty(&report)
            .map_err(|error| format!("cannot encode report: {error}"))?
    );
    Ok(())
}

fn run() -> Result<(), String> {
    let mut args = env::args().skip(1);
    match args.next().as_deref() {
        Some("fingerprint") => fingerprint_command(args),
        Some("compile") => compile_command(args),
        Some("object") => object_command(args),
        Some("library-object") => library_object_command(args),
        Some("library-verify") => library_verify_command(args),
        Some("bgiovr-map") => bgiovr_map_command(args),
        Some("verify") => verify_command(args),
        Some("bless") => bless_command(args),
        Some("formulations") => formulations_command(args),
        Some("census") => census_command(args),
        Some("decompile") => decompile_command(args),
        Some("source-check") => source_check_command(args),
        Some("link") => link_command(args),
        Some("rebuild") => rebuild_command(args),
        Some("recover-layout") => recover_layout_command(args),
        Some("independent-build") => independent_build_command(args),
        Some("exe-diff") => executable_diff_command(args),
        Some("bootstrap") => bootstrap_command(args),
        _ => usage(),
    }
}

fn main() {
    if let Err(error) = run() {
        eprintln!("qmajik-recomp: {error}");
        std::process::exit(1);
    }
}
