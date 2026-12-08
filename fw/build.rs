use std::{env, fs, path::PathBuf};

fn main() {
    println!("cargo::rerun-if-env-changed=BPSU_AUX_OUTPUT_MV");
    let nominal_mv = match env::var("BPSU_AUX_OUTPUT_MV") {
        Err(env::VarError::NotPresent) => 5000,
        Ok(value) if value == "5000" => 5000,
        Ok(value) if value == "9000" => 9000,
        _ => panic!("BPSU_AUX_OUTPUT_MV must be 5000 or 9000 for the fitted jumpers"),
    };

    let out_dir = PathBuf::from(env::var_os("OUT_DIR").expect("Cargo output directory"));
    fs::write(out_dir.join("aux_output_mv.rs"), nominal_mv.to_string())
        .expect("write nominal auxiliary output voltage");
}
