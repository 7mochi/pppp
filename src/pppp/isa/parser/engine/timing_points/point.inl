inline bool parse_timing_point_canonical_int(const char* p, const char* end, pppp_int64& out) {
    const unsigned digits = digit_run8(p, end);
    if (!digits || digits > 8 || p + digits != end) return false;
    out = static_cast<pppp_int64>(swar_parse_u64(p, digits, end));

    return true;
}

inline bool parse_timing_point(const char* p, const char* end, int time_offset, pppp::TimingPoint& out) {
    double time = 0, beat_length = 0;
    pppp_int64 rest[6] = {4, 0, 0, 100, 1, 0};
    bool parsed_fast = false;

    {
        const char* q = p;
        const unsigned time_digits = digit_run8(q, end);
        if (time_digits >= 1 && time_digits <= 8 && q + time_digits < end && q[time_digits] == ',') {
            const pppp_uint64 time_value = swar_parse_u64(q, time_digits, end);
            q += time_digits + 1;
            double fast_beat_length;
            const char* bq = parse_short_decimal(q, end, fast_beat_length);
            if (bq && bq < end && *bq == ',') {
                pppp_int64 fast_rest[6] = {4, 0, 0, 100, 1, 0};
                const char* rq = bq;
                bool ok = true;
                for (int i = 0; i < 6 && ok; ++i) {
                    if (rq >= end || *rq != ',') {
                        ok = false;
                        break;
                    }
                    ++rq;
                    const char* field_end = rq;
                    while (field_end < end && *field_end != ',') ++field_end;
                    if (field_end == rq) {
                        ok = false;
                    } else if (i == 4) {
                        if (field_end - rq == 1 && (*rq == '0' || *rq == '1')) fast_rest[i] = *rq == '1';
                        else ok = false;
                    } else if (i == 0 && *rq == '0') {
                        fast_rest[i] = 4;
                    } else {
                        pppp_int64 value;
                        if (!parse_timing_point_canonical_int(rq, field_end, value) || (i == 0 && value <= 0))
                            ok = false;
                        else fast_rest[i] = value;
                    }
                    rq = field_end;
                }
                if (ok) {
                    time = static_cast<double>(time_value);
                    beat_length = fast_beat_length;
                    for (int i = 0; i < 6; ++i) rest[i] = fast_rest[i];
                    p = rq;
                    parsed_fast = true;
                }
            }
        }
    }

    if (!parsed_fast) {
        const char* q = utils::parse_osu_double(p, end, time);
        if (q == p || q >= end || *q != ',') return false;
        p = q + 1;
        q = parse_beat_length(p, end, beat_length);
        if (q == p) return false;
        p = q;

        // the six legacy fields after the beat length are meter, sample set, sample index,
        // volume, uninherited and effects, with the reference defaults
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
