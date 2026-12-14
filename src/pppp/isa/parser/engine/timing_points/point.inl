inline bool parse_timing_point(const char* p, const char* end, int time_offset, pppp::TimingPoint& out) {
    double time, beat_length;
    const char* q = utils::parse_osu_double(p, end, time);
    if (q == p || q >= end || *q != ',') return false;
    p = q + 1;
    q = parse_beat_length(p, end, beat_length);
    if (q == p) return false;
    p = q;

    // the six legacy fields after the beat length are meter, sample set, sample index,
    // volume, uninherited and effects, with the reference defaults
    pppp_int64 rest[6] = {4, 0, 0, 100, 1, 0};
    for (int i = 0; i < 6 && p < end; ++i) {
        if (*p++ != ',') return false;
        const char* field_end = find_byte(',', p, end);
        if (p == field_end) return false;
        if (i == 4) {
            // a missing uninherited field leaves the default 1, a present one is uninherited
            // exactly when it starts with '1'
            rest[i] = *p == '1';
        } else if (i == 0 && *p == '0') {
            // the official decoder treats any meter field beginning in 0 as 4/4
            rest[i] = 4;
        } else {
            q = utils::parse_osu_int(p, field_end, rest[i]);
            if (q == p || q != field_end || (i == 0 && rest[i] <= 0)) return false;
        }
        p = field_end;
    }

    const nonstd::optional<pppp::SampleSet::Value> sample_set = parse_sample_set(rest[1]);
    // additional legacy columns are ignored by the official decoder, an uninherited
    // (red) point must have a real beat length, only an inherited one may be NaN
    if ((p < end && *p != ',') || (rest[4] != 0 && beat_length != beat_length)) return false;
    out.time = time + time_offset;
    out.beat_length = beat_length;
    out.meter = static_cast<int>(rest[0]);
    out.sample_set = sample_set.has_value() ? *sample_set : pppp::SampleSet::NONE;
    out.sample_index = static_cast<int>(rest[2]);
    out.volume = static_cast<int>(rest[3]);
    out.uninherited = rest[4] != 0;
    out.effects = static_cast<unsigned>(rest[5]);

    return true;
}
