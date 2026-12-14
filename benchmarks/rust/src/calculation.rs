use rosu_pp::{Difficulty, Performance};

use crate::cases::{Case, Values, load_map};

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

pub fn performance<'a>(
    case: &Case,
    difficulty: rosu_pp::any::DifficultyAttributes,
) -> Performance<'a> {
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
