use serde::{Deserialize, Serialize};
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

#[derive(Clone, Debug, Deserialize, Serialize)]
#[serde(deny_unknown_fields)]
pub struct AssemblyRewrite {
    pub public: String,
    pub instruction: String,
    pub replacement: Vec<String>,
    pub reason: String,
}

#[derive(Debug, Serialize)]
pub struct AppliedAssemblyRewrite {
    pub public: String,
    pub instruction: String,
    pub replacement: Vec<String>,
    pub reason: String,
}

#[derive(Debug, Serialize)]
pub struct CompileResult {
    pub command: String,
    pub compiler_output: String,
    pub assembler_output: Option<String>,
    pub assembly_rewrites: Vec<AppliedAssemblyRewrite>,
    pub object_path: String,
    pub object_bytes: usize,
}

#[derive(Debug, Serialize)]
pub struct AssembleResult {
    pub command: String,
    pub assembler_output: String,
    pub object_path: String,
    pub object_bytes: usize,
}

fn dos_source_name(path: &Path, expected_extension: &str) -> Result<String, String> {
    let name = path
        .file_name()
        .and_then(|name| name.to_str())
        .ok_or("source path has no UTF-8 file name")?;
    let (stem, extension) = name
        .rsplit_once('.')
        .ok_or_else(|| format!("source must have a .{expected_extension} extension"))?;
    if !extension.eq_ignore_ascii_case(expected_extension)
        || stem.is_empty()
        || stem.len() > 8
        || !stem
            .bytes()
            .all(|byte| byte.is_ascii_alphanumeric() || byte == b'_')
    {
        return Err(format!(
            "source name must be an 8.3-compatible NAME.{}",
            expected_extension.to_ascii_uppercase()
        ));
    }
    Ok(name.to_ascii_uppercase())
}

fn dos_name(path: &Path) -> Result<String, String> {
    dos_source_name(path, "c")
}

fn generated_object_path(source: &Path) -> Result<PathBuf, String> {
    let stem = source
        .file_stem()
        .and_then(|stem| stem.to_str())
        .ok_or("source path has no UTF-8 stem")?;
    Ok(source.with_file_name(format!("{}.OBJ", stem.to_ascii_uppercase())))
}

/// Return the persistent object path for a recovered source file.
///
/// Turbo tools write beside their input because DOSBox mounts the source
/// directory as a drive. Recovered C and DOS-ABI sources are special-cased so
/// callers consistently use `recomp/objects`, while probes and other
/// standalone sources retain the historical beside-source layout.
pub fn object_path(source: &Path) -> Result<PathBuf, String> {
    let generated = generated_object_path(source)?;
    let source_directory = source.parent().ok_or("source has no parent directory")?;
    let recomp_directory = source_directory.parent();
    let is_recovered_source = source_directory
        .file_name()
        .and_then(|name| name.to_str())
        .is_some_and(|name| name == "source" || name == "dos")
        && recomp_directory
            .and_then(Path::file_name)
            .and_then(|name| name.to_str())
            .is_some_and(|name| name == "recomp");
    if is_recovered_source {
        Ok(recomp_directory
            .expect("recovered source directory has a parent")
            .join("objects")
            .join(generated.file_name().expect("generated object has a name")))
    } else {
        Ok(generated)
    }
}

pub fn assemble_turbo_asm(
    dosbox: &Path,
    toolchain: &Path,
    source: &Path,
) -> Result<AssembleResult, String> {
    let toolchain = toolchain
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", toolchain.display()))?;
    let source = source
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", source.display()))?;
    let source_directory = source.parent().ok_or("source has no parent directory")?;
    let source_name = dos_source_name(&source, "asm")?;
    let object = object_path(&source)?;
    let generated_object = generated_object_path(&source)?;
    let log = source_directory.join("ASSEMBLE.TXT");
    let assembler = toolchain.join("TC/TASM.EXE");

    if !assembler.is_file() {
        return Err(format!(
            "toolchain is missing {}; bootstrap Turbo Assembler 1.0",
            assembler.display()
        ));
    }
    if generated_object != object {
        fs::create_dir_all(object.parent().expect("object has a parent directory"))
            .map_err(|error| format!("cannot create object directory: {error}"))?;
    }
    for stale in [&object, &generated_object, &log] {
        if stale.exists() {
            fs::remove_file(stale)
                .map_err(|error| format!("cannot remove stale {}: {error}", stale.display()))?;
        }
    }

    let generated_name = generated_object
        .file_name()
        .and_then(|name| name.to_str())
        .ok_or("generated object has no UTF-8 file name")?
        .to_ascii_uppercase();
    let command = format!(r"C:\TC\TASM.EXE /ml {source_name},{generated_name} > ASSEMBLE.TXT");
    run_dosbox(
        dosbox,
        &toolchain,
        source_directory,
        std::slice::from_ref(&command),
    )?;
    let assembler_output = fs::read_to_string(&log)
        .map_err(|error| format!("assembler did not create {}: {error}", log.display()))?;
    if !generated_object.is_file() {
        return Err(format!(
            "Turbo Assembler did not create {}\n{}",
            generated_object.display(),
            assembler_output
        ));
    }
    if generated_object != object {
        fs::rename(&generated_object, &object).map_err(|error| {
            format!(
                "cannot move generated object {} to {}: {error}",
                generated_object.display(),
                object.display()
            )
        })?;
    }
    let object_bytes = object
        .metadata()
        .map_err(|error| format!("cannot inspect {}: {error}", object.display()))?
        .len() as usize;
    fs::remove_file(&log).map_err(|error| {
        format!(
            "cannot remove generated assembler log {}: {error}",
            log.display()
        )
    })?;
    Ok(AssembleResult {
        command,
        assembler_output: assembler_output.replace('\r', ""),
        object_path: object.display().to_string(),
        object_bytes,
    })
}

fn assembly_path(source: &Path) -> Result<PathBuf, String> {
    let stem = source
        .file_stem()
        .and_then(|stem| stem.to_str())
        .ok_or("source path has no UTF-8 stem")?;
    Ok(source.with_file_name(format!("{}.ASM", stem.to_ascii_uppercase())))
}

fn validate_flags(flags: &[String]) -> Result<(), String> {
    for flag in flags {
        if !flag.starts_with('-')
            || flag.len() < 2
            || flag
                .chars()
                .any(|character| character.is_whitespace() || "&|<>^\"".contains(character))
        {
            return Err(format!("unsafe or malformed compiler flag: {flag:?}"));
        }
    }
    Ok(())
}

fn run_dosbox(
    dosbox: &Path,
    toolchain: &Path,
    source_directory: &Path,
    commands: &[String],
) -> Result<(), String> {
    let mut command = Command::new(dosbox);
    command
        .env("SDL_AUDIODRIVER", "dummy")
        .env("SDL_VIDEODRIVER", "offscreen")
        .args(["--noprimaryconf", "--nolocalconf", "--exit"])
        .args(["-set", "sdl fullscreen=false"])
        .args(["-set", "sdl output=texture"])
        .args([
            "-c",
            &format!("mount c \"{}\"", toolchain.display()),
            "-c",
            &format!("mount d \"{}\"", source_directory.display()),
            "-c",
            r"set PATH=C:\TC",
            "-c",
            "d:",
        ]);
    for dos_command in commands {
        command.args(["-c", dos_command]);
    }
    let output = command
        .output()
        .map_err(|error| format!("cannot run {}: {error}", dosbox.display()))?;
    if !output.status.success() {
        return Err(format!(
            "DOSBox failed with {}\n{}",
            output.status,
            String::from_utf8_lossy(&output.stderr)
        ));
    }
    Ok(())
}

fn apply_assembly_rewrite(
    assembly: &mut String,
    rewrite: &AssemblyRewrite,
) -> Result<AppliedAssemblyRewrite, String> {
    if rewrite.public.is_empty()
        || rewrite.instruction.is_empty()
        || rewrite.replacement.is_empty()
        || rewrite.reason.is_empty()
        || rewrite
            .replacement
            .iter()
            .any(|instruction| instruction.is_empty())
    {
        return Err("assembly rewrite fields must not be empty".into());
    }
    let start_marker = format!("{}\tproc", rewrite.public);
    let end_marker = format!("{}\tendp", rewrite.public);
    let start = assembly
        .find(&start_marker)
        .ok_or_else(|| format!("generated assembly has no {} public", rewrite.public))?;
    let end = assembly[start..]
        .find(&end_marker)
        .map(|relative| start + relative)
        .ok_or_else(|| format!("generated assembly has no end for {}", rewrite.public))?;
    let needle = format!("\t{}", rewrite.instruction);
    let matches = assembly[start..end]
        .match_indices(&needle)
        .collect::<Vec<_>>();
    if matches.len() != 1 {
        return Err(format!(
            "assembly rewrite for {} expected one {:?} instruction, found {}",
            rewrite.public,
            rewrite.instruction,
            matches.len()
        ));
    }
    let newline = if assembly.contains("\r\n") {
        "\r\n"
    } else {
        "\n"
    };
    let replacement = rewrite
        .replacement
        .iter()
        .map(|instruction| format!("\t{instruction}"))
        .collect::<Vec<_>>()
        .join(newline);
    let at = start + matches[0].0;
    assembly.replace_range(at..at + needle.len(), &replacement);
    Ok(AppliedAssemblyRewrite {
        public: rewrite.public.clone(),
        instruction: rewrite.instruction.clone(),
        replacement: rewrite.replacement.clone(),
        reason: rewrite.reason.clone(),
    })
}

pub fn compile_turbo_c(
    dosbox: &Path,
    toolchain: &Path,
    source: &Path,
    flags: &[String],
) -> Result<CompileResult, String> {
    compile_turbo_c_with_rewrites(dosbox, toolchain, source, flags, &[])
}

pub fn compile_turbo_c_with_rewrites(
    dosbox: &Path,
    toolchain: &Path,
    source: &Path,
    flags: &[String],
    rewrites: &[AssemblyRewrite],
) -> Result<CompileResult, String> {
    let toolchain = toolchain
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", toolchain.display()))?;
    let source = source
        .canonicalize()
        .map_err(|error| format!("cannot resolve {}: {error}", source.display()))?;
    let source_directory = source.parent().ok_or("source has no parent directory")?;
    let source_name = dos_name(&source)?;
    let object = object_path(&source)?;
    let generated_object = generated_object_path(&source)?;
    let assembly = assembly_path(&source)?;
    let log = source_directory.join("COMPILE.TXT");
    let assembler_log = source_directory.join("ASSEMBLE.TXT");

    for required in ["TC/TCC.EXE", "TC/INCLUDE"] {
        let path = toolchain.join(required);
        if !path.exists() {
            return Err(format!(
                "toolchain is missing {}; expected an installed Turbo C tree",
                path.display()
            ));
        }
    }
    if !rewrites.is_empty() {
        let assembler = toolchain.join("TC/TASM.EXE");
        if !assembler.is_file() {
            return Err(format!(
                "assembly rewrites require {}; bootstrap Turbo Assembler 1.0",
                assembler.display()
            ));
        }
    }
    validate_flags(flags)?;

    if generated_object != object {
        fs::create_dir_all(object.parent().expect("object has a parent directory"))
            .map_err(|error| format!("cannot create object directory: {error}"))?;
    }

    // Never accept a stale object after a failed compiler invocation.
    for stale in [&object, &generated_object, &log, &assembler_log] {
        if stale.exists() {
            fs::remove_file(stale)
                .map_err(|error| format!("cannot remove stale {}: {error}", stale.display()))?;
        }
    }
    if !rewrites.is_empty() && assembly.exists() {
        fs::remove_file(&assembly)
            .map_err(|error| format!("cannot remove stale {}: {error}", assembly.display()))?;
    }

    let mut compiler_command = if rewrites.is_empty() {
        String::from(r"C:\TC\TCC.EXE -c -IC:\TC\INCLUDE")
    } else {
        String::from(r"C:\TC\TCC.EXE -S -IC:\TC\INCLUDE")
    };
    for flag in flags {
        if !rewrites.is_empty() && matches!(flag.as_str(), "-B" | "-S") {
            continue;
        }
        compiler_command.push(' ');
        compiler_command.push_str(flag);
    }
    compiler_command.push(' ');
    compiler_command.push_str(&source_name);
    compiler_command.push_str(" > COMPILE.TXT");

    run_dosbox(
        dosbox,
        &toolchain,
        source_directory,
        std::slice::from_ref(&compiler_command),
    )?;
    let compiler_output = fs::read_to_string(&log)
        .map_err(|error| format!("compiler did not create {}: {error}", log.display()))?;
    let mut applied_rewrites = Vec::new();
    let mut assembler_output = None;
    let command = if rewrites.is_empty() {
        compiler_command.clone()
    } else {
        let mut generated = fs::read_to_string(&assembly).map_err(|error| {
            format!(
                "Turbo C did not create generated assembly {}: {error}\n{}",
                assembly.display(),
                compiler_output
            )
        })?;
        for rewrite in rewrites {
            applied_rewrites.push(apply_assembly_rewrite(&mut generated, rewrite)?);
        }
        fs::write(&assembly, generated)
            .map_err(|error| format!("cannot update {}: {error}", assembly.display()))?;
        let assembly_name = assembly
            .file_name()
            .and_then(|name| name.to_str())
            .ok_or("generated assembly has no UTF-8 file name")?
            .to_ascii_uppercase();
        let object_name = object
            .file_name()
            .and_then(|name| name.to_str())
            .ok_or("object has no UTF-8 file name")?
            .to_ascii_uppercase();
        let assembler_command =
            format!(r"C:\TC\TASM.EXE /ml {assembly_name},{object_name} > ASSEMBLE.TXT");
        run_dosbox(
            dosbox,
            &toolchain,
            source_directory,
            std::slice::from_ref(&assembler_command),
        )?;
        let output = fs::read_to_string(&assembler_log).map_err(|error| {
            format!(
                "Turbo Assembler did not create {}: {error}",
                assembler_log.display()
            )
        })?;
        assembler_output = Some(output.replace('\r', ""));
        format!("{compiler_command}; {assembler_command}")
    };
    if !generated_object.is_file() {
        return Err(format!(
            "Turbo C did not create {}\n{}",
            generated_object.display(),
            compiler_output
        ));
    }
    if generated_object != object {
        fs::rename(&generated_object, &object).map_err(|error| {
            format!(
                "cannot move generated object {} to {}: {error}",
                generated_object.display(),
                object.display()
            )
        })?;
    }
    let object_bytes = object
        .metadata()
        .map_err(|error| format!("cannot inspect {}: {error}", object.display()))?
        .len() as usize;
    for generated_log in [&log, &assembler_log] {
        if generated_log.exists() {
            fs::remove_file(generated_log).map_err(|error| {
                format!(
                    "cannot remove generated compiler log {}: {error}",
                    generated_log.display()
                )
            })?;
        }
    }
    if !rewrites.is_empty() && assembly.exists() {
        fs::remove_file(&assembly).map_err(|error| {
            format!(
                "cannot remove generated assembly {}: {error}",
                assembly.display()
            )
        })?;
    }
    Ok(CompileResult {
        command,
        compiler_output: compiler_output.replace('\r', ""),
        assembler_output,
        assembly_rewrites: applied_rewrites,
        object_path: object.display().to_string(),
        object_bytes,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn putimage_rewrite() -> AssemblyRewrite {
        AssemblyRewrite {
            public: "_putimage".into(),
            instruction: "sub\tsp,2".into(),
            replacement: vec!["dec\tsp".into(), "dec\tsp".into()],
            reason: "fixture".into(),
        }
    }

    #[test]
    fn rewrite_is_scoped_to_one_public_and_preserves_crlf() {
        let mut assembly =
            "_other\tproc\tfar\r\n\tsub\tsp,2\r\n_other\tendp\r\n_putimage\tproc\tfar\r\n\tsub\tsp,2\r\n_putimage\tendp\r\n"
                .to_owned();
        apply_assembly_rewrite(&mut assembly, &putimage_rewrite()).unwrap();
        assert!(assembly.contains("_other\tproc\tfar\r\n\tsub\tsp,2\r\n"));
        assert!(
            assembly.contains("_putimage\tproc\tfar\r\n\tdec\tsp\r\n\tdec\tsp\r\n_putimage\tendp")
        );
    }

    #[test]
    fn rewrite_refuses_ambiguous_generated_code() {
        let mut assembly =
            "_putimage\tproc\tfar\n\tsub\tsp,2\n\tsub\tsp,2\n_putimage\tendp\n".to_owned();
        let error = apply_assembly_rewrite(&mut assembly, &putimage_rewrite()).unwrap_err();
        assert!(error.contains("expected one"));
        assert!(error.contains("found 2"));
    }

    #[test]
    fn recovered_source_objects_use_the_object_directory() {
        let source = Path::new("/tmp/qmajik/recomp/source/gameinit.c");
        assert_eq!(
            object_path(source).unwrap(),
            Path::new("/tmp/qmajik/recomp/objects/GAMEINIT.OBJ")
        );
    }

    #[test]
    fn standalone_source_objects_remain_beside_the_source() {
        let source = Path::new("/tmp/qmajik/recomp/probes/example.c");
        assert_eq!(
            object_path(source).unwrap(),
            Path::new("/tmp/qmajik/recomp/probes/EXAMPLE.OBJ")
        );
    }
}
