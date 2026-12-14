use pppp_bench::{evaluate, load_cases};
use serde::Serialize;
use std::env;
use std::fs;
use std::path::PathBuf;

#[derive(Serialize)]
struct ValuesResult {
    schema_version: u32,
    library: &'static str,
    language: &'static str,
    version: &'static str,
    cases: Vec<pppp_bench::Values>,
}

fn main() {
    let mut output = None;
    let mut args = env::args().skip(1);
    while let Some(arg) = args.next() {
        if arg == "--values" {
            output = args.next().map(PathBuf::from);
        }
    }

    let output = output.unwrap_or_else(|| {
        eprintln!("usage: values --values <path>");
        std::process::exit(2);
    });

    let manifest = load_cases().unwrap_or_else(|error| {
        eprintln!("{error}");
        std::process::exit(1);
    });

    let cases = manifest
        .cases
        .iter()
        .map(|case| {
            evaluate(case).unwrap_or_else(|error| {
                eprintln!("{error}");
                std::process::exit(1);
            })
        })
        .collect();

    let values = ValuesResult {
        schema_version: 1,
        library: "rosu-pp",
        language: "rust",
        version: env!("CARGO_PKG_VERSION"),
        cases,
    };

    fs::write(&output, serde_json::to_vec_pretty(&values).unwrap()).unwrap_or_else(|error| {
        eprintln!("{}: {error}", output.display());
        std::process::exit(1);
    });
}
