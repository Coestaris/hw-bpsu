use std::{env, fs, path::PathBuf};

fn main() {
    let schema = "bpsu_frame.ksy";
    println!("cargo::rerun-if-changed={schema}");

    let generated = kaitai_codegen::compile_file(schema).expect("compile BPSU frame schema");
    assert!(
        generated.warnings.is_empty(),
        "BPSU frame schema warnings: {:?}",
        generated.warnings
    );
    for dependency in generated.dependencies {
        println!("cargo::rerun-if-changed={}", dependency.display());
    }
    let out_dir = PathBuf::from(env::var_os("OUT_DIR").expect("Cargo output directory"));
    fs::write(out_dir.join("bpsu_frame.rs"), generated.code).expect("write BPSU frame parser");
}
