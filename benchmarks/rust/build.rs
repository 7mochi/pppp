use serde_json::Value;
use std::env;
use std::fmt::Write;
use std::fs;
use std::path::PathBuf;

fn name(id: &str) -> String {
    id.chars()
        .map(|c| if c.is_ascii_alphanumeric() { c } else { '_' })
        .collect()
}

fn main() {
    let root = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap());
    let path = root.join("../cases.json");
    println!("cargo:rerun-if-changed={}", path.display());

    let document: Value = serde_json::from_str(&fs::read_to_string(&path).unwrap()).unwrap();

    let mut output = String::new();
    for case in document["cases"].as_array().unwrap() {
        let id = case["id"].as_str().unwrap();
        let stem = name(id);
        for operation in ["parse", "difficulty", "performance", "summary"] {
            writeln!(
                output,
                "#[divan::bench(name = \"{operation}/{id}\")]\nfn {operation}_{stem}(bencher: Bencher) {{ {operation}_bench(bencher, \"{id}\"); }}"
            )
            .unwrap();
        }
        if let Some(operations) = case.get("operations").and_then(Value::as_array) {
            for operation in operations {
                let operation = operation.as_str().unwrap();
                writeln!(
                    output,
                    "#[divan::bench(name = \"{operation}/{id}\")]\nfn {operation}_{stem}(bencher: Bencher) {{ {operation}_bench(bencher, \"{id}\"); }}"
                )
                .unwrap();
            }
        }
    }

    let out = PathBuf::from(env::var("OUT_DIR").unwrap()).join("bench_cases.rs");
    fs::write(out, output).unwrap();
}
