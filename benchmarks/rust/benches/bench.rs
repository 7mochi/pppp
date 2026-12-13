use divan::{black_box, Bencher};
use pppp_bench::{load_cases, load_map, mods_bits, performance, read_map, Case, Cases};
use rosu_pp::{Beatmap, Difficulty};
use std::sync::OnceLock;

static CASES: OnceLock<Cases> = OnceLock::new();

fn main() {
    divan::main();
}

fn cases() -> &'static Cases {
    CASES.get_or_init(|| load_cases().expect("cannot load benchmark cases"))
}

fn case(id: &str) -> &'static Case {
    cases().cases.iter().find(|case| case.id == id).unwrap()
}

fn parse_bench(bencher: Bencher, id: &str) {
    let bytes = read_map(case(id)).unwrap();
    bencher.bench_local(|| Beatmap::from_bytes(black_box(&bytes)).unwrap());
}

fn difficulty_bench(bencher: Bencher, id: &str) {
    let case = case(id);
    let map = load_map(case).unwrap();
    let difficulty = Difficulty::new().mods(mods_bits(&case.mods).unwrap());
    bencher.bench_local(|| difficulty.calculate(black_box(&map)));
}

fn performance_bench(bencher: Bencher, id: &str) {
    let case = case(id);
    let map = load_map(case).unwrap();
    let difficulty = Difficulty::new().mods(mods_bits(&case.mods).unwrap());
    let attributes = difficulty.calculate(&map);
    bencher.bench_local(|| performance(case, attributes.clone()).calculate());
}

fn summary_bench(bencher: Bencher, id: &str) {
    let case = case(id);
    let map = load_map(case).unwrap();
    let difficulty = Difficulty::new().mods(mods_bits(&case.mods).unwrap());
    bencher.bench_local(|| {
        let attrs = difficulty.calculate(&map);
        (attrs.stars(), attrs.max_combo())
    });
}

fn calculate_stars(map: &Beatmap, combinations: &[u32]) -> f64 {
    combinations
        .iter()
        .map(|&bits| Difficulty::new().mods(bits).calculate(map).stars())
        .last()
        .unwrap_or(0.0)
}

fn osu_visibility_bench(bencher: Bencher, id: &str) {
    let map = load_map(case(id)).unwrap();
    bencher.bench_local(|| calculate_stars(&map, &[0, 8, 1024, 8 | 1024]));
}

fn osu_rate_visibility_bench(bencher: Bencher, id: &str) {
    let map = load_map(case(id)).unwrap();
    let combinations: Vec<u32> = (0..3)
        .flat_map(|rate| [0, 8, 1024, 8 | 1024].map(|visibility| [0, 64, 256][rate] | visibility))
        .collect();
    bencher.bench_local(|| calculate_stars(&map, &combinations));
}

fn mania_rate_bench(bencher: Bencher, id: &str) {
    let map = load_map(case(id)).unwrap();
    bencher.bench_local(|| calculate_stars(&map, &[0, 64, 256]));
}

fn mod_group_bench(bencher: Bencher, id: &str) {
    let map = load_map(case(id)).unwrap();
    let combinations: Vec<u32> = [0, 2, 16]
        .into_iter()
        .flat_map(|setting| [0, 64, 256].map(|rate| setting | rate))
        .collect();
    bencher.bench_local(|| calculate_stars(&map, &combinations));
}

fn taiko_mod_group_bench(bencher: Bencher, id: &str) {
    mod_group_bench(bencher, id);
}

fn catch_mod_group_bench(bencher: Bencher, id: &str) {
    mod_group_bench(bencher, id);
}

include!(concat!(env!("OUT_DIR"), "/bench_cases.rs"));
