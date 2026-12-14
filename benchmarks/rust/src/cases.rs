use rosu_pp::Beatmap;
use serde::{Deserialize, Serialize};
use std::env;
use std::fs;
use std::path::{Path, PathBuf};

#[derive(Clone, Debug, Deserialize)]
pub struct Cases {
    pub cases: Vec<Case>,
}

#[derive(Clone, Debug, Deserialize)]
pub struct Case {
    pub id: String,
    pub map: String,
    pub mode: String,
    pub mods: String,
    #[serde(default)]
    pub score: Score,
}

#[derive(Clone, Debug, Default, Deserialize)]
pub struct Score {
    #[serde(default)]
    pub count_miss: u32,
    #[serde(default)]
    pub count_meh: u32,
    #[serde(default)]
    pub count_ok: u32,
    #[serde(default)]
    pub count_good: u32,
    #[serde(default)]
    pub count_great: u32,
    #[serde(default)]
    pub count_perfect: u32,
    #[serde(default)]
    pub count_small_tick_miss: u32,
    #[serde(default)]
    pub count_small_tick_hit: u32,
    #[serde(default)]
    pub count_large_tick_miss: u32,
    #[serde(default)]
    pub count_large_tick_hit: u32,
    pub count_slider_tail_hit: Option<u32>,
    pub max_combo: Option<u32>,
    pub accuracy: Option<f64>,
}

#[derive(Clone, Debug, Serialize)]
pub struct Values {
    pub id: String,
    pub stars: f64,
    pub max_combo: u32,
    pub pp: f64,
}

pub fn root_directory() -> PathBuf {
    if let Ok(root) = env::var("PPPP_BENCH_ROOT") {
        return PathBuf::from(root);
    }

    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("../..")
        .canonicalize()
        .expect("cannot resolve the pppp root")
}

pub fn cases_path() -> PathBuf {
    match env::var("PPPP_BENCH_CASES") {
        Ok(path) => PathBuf::from(path),
        Err(_) => root_directory().join("benchmarks/cases.json"),
    }
}

pub fn load_cases() -> Result<Cases, String> {
    let path = cases_path();
    let text = fs::read_to_string(&path).map_err(|error| format!("{}: {error}", path.display()))?;
    serde_json::from_str(&text).map_err(|error| format!("{}: {error}", path.display()))
}

pub fn read_map(case: &Case) -> Result<Vec<u8>, String> {
    let path = root_directory().join(&case.map);
    fs::read(&path).map_err(|error| format!("{}: {error}", path.display()))
}

pub fn load_map(case: &Case) -> Result<Beatmap, String> {
    let bytes = read_map(case)?;
    Beatmap::from_bytes(&bytes).map_err(|error| format!("{}: {error}", case.id))
}
