use rosu_pp::{Beatmap, Difficulty, Performance};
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

pub fn mods_bits(spec: &str) -> Result<u32, String> {
    if spec.trim().is_empty() || spec == "NM" {
        return Ok(0);
    }

    let mut bits = 0;
    for acronym in spec.split(|c: char| c == ',' || c.is_whitespace()) {
        let acronym = acronym.trim();
        if acronym.is_empty() || acronym == "NM" {
            continue;
        }

        bits |= match acronym {
            "NF" => 1,
            "EZ" => 2,
            "TD" => 4,
            "HD" => 8,
            "HR" => 16,
            "SD" => 32,
            "DT" => 64,
            "RX" => 128,
            "HT" => 256,
            "NC" => 512,
            "FL" => 1024,
            "AT" => 2048,
            "SO" => 4096,
            "AP" => 8192,
            "PF" => 16384,
            "4K" => 1 << 15,
            "5K" => 1 << 16,
            "6K" => 1 << 17,
            "7K" => 1 << 18,
            "8K" => 1 << 19,
            "FI" => 1 << 20,
            "RD" => 1 << 21,
            "CN" => 1 << 22,
            "TP" => 1 << 23,
            "9K" => 1 << 24,
            "CO" => 1 << 25,
            "1K" => 1 << 26,
            "3K" => 1 << 27,
            "2K" => 1 << 28,
            "V2" => 1 << 29,
            "MR" => 1 << 30,
            other => return Err(format!("unknown mod acronym: {other}")),
        };
    }

    Ok(bits)
}

pub fn performance<'a>(case: &Case, difficulty: rosu_pp::any::DifficultyAttributes) -> Performance<'a> {
    let bits = mods_bits(&case.mods).expect("invalid mods");
    let max_combo = case
        .score
        .max_combo
        .unwrap_or_else(|| difficulty.max_combo());
    let slider_count = match &difficulty {
        rosu_pp::any::DifficultyAttributes::Osu(attrs) => attrs.n_sliders,
        _ => 0,
    };
    let mut performance = Performance::new(difficulty)
        .mods(bits)
        .combo(max_combo)
        .misses(case.score.count_miss)
        .n_geki(case.score.count_perfect)
        .n300(case.score.count_great)
        .n_katu(case.score.count_good)
        .n100(case.score.count_ok)
        .n50(case.score.count_meh);

    if case.mode == "osu" {
        performance = performance
            .large_tick_hits(case.score.count_large_tick_hit)
            .small_tick_hits(case.score.count_small_tick_hit)
            .slider_end_hits(case.score.count_slider_tail_hit.unwrap_or(slider_count));
    }

    if case.mode == "catch" {
        performance = performance
            .n100(case.score.count_large_tick_hit)
            .n50(case.score.count_small_tick_hit);
    }

    if let Some(accuracy) = case.score.accuracy {
        performance = performance.accuracy(accuracy * 100.0);
    }

    performance
}

pub fn evaluate(case: &Case) -> Result<Values, String> {
    let map = load_map(case)?;
    let bits = mods_bits(&case.mods)?;
    let difficulty = Difficulty::new().mods(bits).calculate(&map);
    let stars = difficulty.stars();
    let max_combo = difficulty.max_combo();
    let pp = performance(case, difficulty).calculate().pp();

    Ok(Values {
        id: case.id.clone(),
        stars,
        max_combo,
        pp,
    })
}
