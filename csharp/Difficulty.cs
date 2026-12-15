using System;

namespace Pppp {
    /// <summary>Star rating and maximum combo.</summary>
    public sealed class DifficultySummary {
        private readonly double starRating;
        private readonly int maxCombo;

        internal DifficultySummary(double starRating, int maxCombo) {
            this.starRating = starRating;
            this.maxCombo = maxCombo;
        }

        /// <summary>The calculated star rating.</summary>
        public double StarRating {
            get { return starRating; }
        }

        /// <summary>The maximum achievable combo.</summary>
        public int MaxCombo {
            get { return maxCombo; }
        }
    }

    /// <summary>Difficulty calculator on maps of any mode.</summary>
    public sealed unsafe class Difficulty {
        /// <summary>Specify mods.</summary>
        public Mods Mods { get; set; }

        /// <summary>Calculate for this ruleset instead of the beatmap's own mode.</summary>
        public Ruleset? Ruleset { get; set; }

        /// <summary>Adjust the clock rate used in the calculation.</summary>
        public double? ClockRate { get; set; }

        /// <summary>Calculate only stars and maximum combo.</summary>
        public DifficultySummary CalculateSummary(Beatmap beatmap) {
            if (beatmap == null) {
                throw new ArgumentNullException("beatmap");
            }

            Ruleset ruleset = Ruleset.HasValue ? Ruleset.Value : (Pppp.Ruleset)beatmap.Mode;
            using (RulesetHandle rulesetHandle = Native.CreateRuleset(ruleset))
            using (ModsHandle mods = Native.CreateMods(Mods, ruleset)) {
                PpppMods* modsPointer = mods != null ? mods.Pointer : null;
                switch (ruleset) {
                case Pppp.Ruleset.Osu: {
                    PpppNativeOsuDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_OsuDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                            &calculator));
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                          ClockRate.Value));
                        }

                        double stars = 0.0;
                        int combo = 0;
                        Native.Check(Native.Pppp_OsuDifficultyCalculator_CalculateSummary(calculator.handle,
                                                                                          modsPointer, &stars,
                                                                                          &combo));

                        return new DifficultySummary(stars, combo);
                    } finally {
                        Native.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle);
                        GC.KeepAlive(beatmap);
                    }
                }
                case Pppp.Ruleset.Taiko: {
                    PpppNativeTaikoDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_TaikoDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        double stars = 0.0;
                        int combo = 0;
                        Native.Check(Native.Pppp_TaikoDifficultyCalculator_CalculateSummary(calculator.handle,
                                                                                            modsPointer, &stars,
                                                                                            &combo));

                        return new DifficultySummary(stars, combo);
                    } finally {
                        Native.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle);
                        GC.KeepAlive(beatmap);
                    }
                }
                case Pppp.Ruleset.Catch: {
                    PpppNativeCatchDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_CatchDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        double stars = 0.0;
                        int combo = 0;
                        Native.Check(Native.Pppp_CatchDifficultyCalculator_CalculateSummary(calculator.handle,
                                                                                            modsPointer, &stars,
                                                                                            &combo));

                        return new DifficultySummary(stars, combo);
                    } finally {
                        Native.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle);
                        GC.KeepAlive(beatmap);
                    }
                }
                case Pppp.Ruleset.Mania: {
                    PpppNativeManiaDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_ManiaDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        double stars = 0.0;
                        int combo = 0;
                        Native.Check(Native.Pppp_ManiaDifficultyCalculator_CalculateSummary(calculator.handle,
                                                                                            modsPointer, &stars,
                                                                                            &combo));

                        return new DifficultySummary(stars, combo);
                    } finally {
                        Native.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle);
                        GC.KeepAlive(beatmap);
                    }
                }
                default:
                    throw new ArgumentOutOfRangeException("ruleset", "ruleset must be one of 0, 1, 2, 3");
                }
            }
        }

        /// <summary>Calculate osu! visibility star ratings (NM, HD, FL and HDFL).</summary>
        public void CalculateOsuVisibilityStarRatings(Beatmap beatmap, uint baseMods, double[] stars,
                                                       int offset) {
            CheckStarBuffer(beatmap, stars, offset, 4);
            using (RulesetHandle ruleset = Native.CreateRuleset(Pppp.Ruleset.Osu)) {
                PpppNativeOsuDifficultyCalculator calculator;
                Native.Check(Native.Pppp_OsuDifficultyCalculator_Create(ruleset.Pointer, beatmap.Map,
                                                                        &calculator));
                try {
                    fixed (double* output = &stars[offset]) {
                        Native.Check(
                            Native.Pppp_OsuDifficultyCalculator_CalculateVisibilityStarRatings(
                                calculator.handle, baseMods, output));
                    }
                } finally {
                    Native.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle);
                    GC.KeepAlive(beatmap);
                }
            }
        }

        /// <summary>Calculate osu! rate and visibility star ratings (NM, HD, FL and HDFL for NM, DT and HT).</summary>
        public void CalculateOsuRateVisibilityStarRatings(Beatmap beatmap, uint difficultyMod,
                                                           double[] stars, int offset) {
            CheckStarBuffer(beatmap, stars, offset, 12);
            using (RulesetHandle ruleset = Native.CreateRuleset(Pppp.Ruleset.Osu)) {
                PpppNativeOsuDifficultyCalculator calculator;
                Native.Check(Native.Pppp_OsuDifficultyCalculator_Create(ruleset.Pointer, beatmap.Map,
                                                                        &calculator));
                try {
                    fixed (double* output = &stars[offset]) {
                        Native.Check(
                            Native.Pppp_OsuDifficultyCalculator_CalculateRateVisibilityStarRatings(
                                calculator.handle, difficultyMod, output));
                    }
                } finally {
                    Native.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle);
                    GC.KeepAlive(beatmap);
                }
            }
        }

        /// <summary>Calculate mania rate star ratings (NM, DT and HT).</summary>
        public void CalculateManiaRateStarRatings(Beatmap beatmap, uint keyMod, double[] stars,
                                                   int offset) {
            CheckStarBuffer(beatmap, stars, offset, 3);
            using (RulesetHandle ruleset = Native.CreateRuleset(Pppp.Ruleset.Mania)) {
                PpppNativeManiaDifficultyCalculator calculator;
                Native.Check(Native.Pppp_ManiaDifficultyCalculator_Create(ruleset.Pointer, beatmap.Map,
                                                                          &calculator));
                try {
                    fixed (double* output = &stars[offset]) {
                        Native.Check(Native.Pppp_ManiaDifficultyCalculator_CalculateRateStarRatings(
                            calculator.handle, keyMod, output));
                    }
                } finally {
                    Native.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle);
                    GC.KeepAlive(beatmap);
                }
            }
        }

        /// <summary>Calculate taiko mod group star ratings (NM/EZ/HR and NM/DT/HT groups).</summary>
        public void CalculateTaikoModGroupStarRatings(Beatmap beatmap, double[] stars, int offset) {
            CheckStarBuffer(beatmap, stars, offset, 9);
            using (RulesetHandle ruleset = Native.CreateRuleset(Pppp.Ruleset.Taiko)) {
                PpppNativeTaikoDifficultyCalculator calculator;
                Native.Check(Native.Pppp_TaikoDifficultyCalculator_Create(ruleset.Pointer, beatmap.Map,
                                                                          &calculator));
                try {
                    fixed (double* output = &stars[offset]) {
                        Native.Check(Native.Pppp_TaikoDifficultyCalculator_CalculateModGroupStarRatings(
                            calculator.handle, output));
                    }
                } finally {
                    Native.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle);
                    GC.KeepAlive(beatmap);
                }
            }
        }

        /// <summary>Calculate catch mod group star ratings (NM/EZ/HR and NM/DT/HT groups).</summary>
        public void CalculateCatchModGroupStarRatings(Beatmap beatmap, double[] stars, int offset) {
            CheckStarBuffer(beatmap, stars, offset, 9);
            using (RulesetHandle ruleset = Native.CreateRuleset(Pppp.Ruleset.Catch)) {
                PpppNativeCatchDifficultyCalculator calculator;
                Native.Check(Native.Pppp_CatchDifficultyCalculator_Create(ruleset.Pointer, beatmap.Map,
                                                                          &calculator));
                try {
                    fixed (double* output = &stars[offset]) {
                        Native.Check(Native.Pppp_CatchDifficultyCalculator_CalculateModGroupStarRatings(
                            calculator.handle, output));
                    }
                } finally {
                    Native.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle);
                    GC.KeepAlive(beatmap);
                }
            }
        }

        private static void CheckStarBuffer(Beatmap beatmap, double[] stars, int offset, int count) {
            if (beatmap == null) {
                throw new ArgumentNullException("beatmap");
            }
            if (stars == null) {
                throw new ArgumentNullException("stars");
            }
            if (offset < 0 || offset > stars.Length - count) {
                throw new ArgumentOutOfRangeException("offset");
            }
        }

        /// <summary>Perform the difficulty calculation.</summary>
        public DifficultyAttributes Calculate(Beatmap beatmap) {
            if (beatmap == null) {
                throw new ArgumentNullException("beatmap");
            }

            Ruleset ruleset = Ruleset.HasValue ? Ruleset.Value : (Pppp.Ruleset)beatmap.Mode;
            using (RulesetHandle rulesetHandle = Native.CreateRuleset(ruleset))
            using (ModsHandle mods = Native.CreateMods(Mods, ruleset)) {
                PpppMods* modsPointer = null;
                if (mods != null) {
                    modsPointer = mods.Pointer;
                }

                switch (ruleset) {
                case Pppp.Ruleset.Osu: {
                    PpppNativeOsuDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_OsuDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                            &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                          ClockRate.Value));
                        }

                        PpppOsuDifficultyAttributes attributes;
                        Native.Check(Native.Pppp_OsuDifficultyCalculator_Calculate(calculator.handle, modsPointer,
                                                                                   &attributes));

                        return Native.FromNative(attributes);
                    } finally {
                        Native.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Taiko: {
                    PpppNativeTaikoDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_TaikoDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppTaikoDifficultyAttributes attributes;
                        Native.Check(Native.Pppp_TaikoDifficultyCalculator_Calculate(calculator.handle, modsPointer,
                                                                                     &attributes));

                        return Native.FromNative(attributes);
                    } finally {
                        Native.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Catch: {
                    PpppNativeCatchDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_CatchDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppCatchDifficultyAttributes attributes;
                        Native.Check(Native.Pppp_CatchDifficultyCalculator_Calculate(calculator.handle, modsPointer,
                                                                                     &attributes));

                        return Native.FromNative(attributes);
                    } finally {
                        Native.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Mania: {
                    PpppNativeManiaDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_ManiaDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppManiaDifficultyAttributes attributes;
                        Native.Check(Native.Pppp_ManiaDifficultyCalculator_Calculate(calculator.handle, modsPointer,
                                                                                     &attributes));

                        return Native.FromNative(attributes);
                    } finally {
                        Native.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                default:
                    throw new ArgumentOutOfRangeException("ruleset", "ruleset must be one of 0, 1, 2, 3");
                }
            }
        }

        /// <summary>Calculate difficulty attributes after each object.</summary>
        public TimedDifficultyAttributes[] CalculateTimed(Beatmap beatmap) {
            if (beatmap == null) {
                throw new ArgumentNullException("beatmap");
            }

            Ruleset ruleset = Ruleset.HasValue ? Ruleset.Value : (Pppp.Ruleset)beatmap.Mode;
            using (RulesetHandle rulesetHandle = Native.CreateRuleset(ruleset))
            using (ModsHandle mods = Native.CreateMods(Mods, ruleset)) {
                PpppMods* modsPointer = null;
                if (mods != null) {
                    modsPointer = mods.Pointer;
                }

                switch (ruleset) {
                case Pppp.Ruleset.Osu: {
                    PpppNativeOsuDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_OsuDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                            &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                          ClockRate.Value));
                        }

                        PpppTimedResult* result = null;
                        try {
                            Native.Check(Native.Pppp_OsuDifficultyCalculator_CalculateTimed(calculator.handle,
                                                                                            modsPointer, &result));
                            PpppTimedOsuDifficultyAttributes[] entries = Native.ReadTimedOsu(result);
                            TimedDifficultyAttributes[] timed = new TimedDifficultyAttributes[entries.Length];
                            for (int i = 0; i < entries.Length; i++) {
                                timed[i] = new TimedDifficultyAttributes(entries[i].time,
                                                                         Native.FromNative(entries[i].attributes));
                            }

                            return timed;
                        } finally {
                            if (result != null) {
                                Native.Pppp_TimedResult_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Taiko: {
                    PpppNativeTaikoDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_TaikoDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppTimedResult* result = null;
                        try {
                            Native.Check(Native.Pppp_TaikoDifficultyCalculator_CalculateTimed(calculator.handle,
                                                                                              modsPointer, &result));
                            PpppTimedTaikoDifficultyAttributes[] entries = Native.ReadTimedTaiko(result);
                            TimedDifficultyAttributes[] timed = new TimedDifficultyAttributes[entries.Length];
                            for (int i = 0; i < entries.Length; i++) {
                                timed[i] = new TimedDifficultyAttributes(entries[i].time,
                                                                         Native.FromNative(entries[i].attributes));
                            }

                            return timed;
                        } finally {
                            if (result != null) {
                                Native.Pppp_TimedResult_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Catch: {
                    PpppNativeCatchDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_CatchDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppTimedResult* result = null;
                        try {
                            Native.Check(Native.Pppp_CatchDifficultyCalculator_CalculateTimed(calculator.handle,
                                                                                              modsPointer, &result));
                            PpppTimedCatchDifficultyAttributes[] entries = Native.ReadTimedCatch(result);
                            TimedDifficultyAttributes[] timed = new TimedDifficultyAttributes[entries.Length];
                            for (int i = 0; i < entries.Length; i++) {
                                timed[i] = new TimedDifficultyAttributes(entries[i].time,
                                                                         Native.FromNative(entries[i].attributes));
                            }

                            return timed;
                        } finally {
                            if (result != null) {
                                Native.Pppp_TimedResult_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Mania: {
                    PpppNativeManiaDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_ManiaDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppTimedResult* result = null;
                        try {
                            Native.Check(Native.Pppp_ManiaDifficultyCalculator_CalculateTimed(calculator.handle,
                                                                                              modsPointer, &result));
                            PpppTimedManiaDifficultyAttributes[] entries = Native.ReadTimedMania(result);
                            TimedDifficultyAttributes[] timed = new TimedDifficultyAttributes[entries.Length];
                            for (int i = 0; i < entries.Length; i++) {
                                timed[i] = new TimedDifficultyAttributes(entries[i].time,
                                                                         Native.FromNative(entries[i].attributes));
                            }
                            return timed;
                        } finally {
                            if (result != null) {
                                Native.Pppp_TimedResult_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                default:
                    throw new ArgumentOutOfRangeException("ruleset", "ruleset must be one of 0, 1, 2, 3");
                }
            }
        }

        /// <summary>Calculate the strain series.</summary>
        public Strains CalculateStrains(Beatmap beatmap) {
            if (beatmap == null) {
                throw new ArgumentNullException("beatmap");
            }

            Ruleset ruleset = Ruleset.HasValue ? Ruleset.Value : (Pppp.Ruleset)beatmap.Mode;
            using (RulesetHandle rulesetHandle = Native.CreateRuleset(ruleset))
            using (ModsHandle mods = Native.CreateMods(Mods, ruleset)) {
                PpppMods* modsPointer = null;
                if (mods != null) {
                    modsPointer = mods.Pointer;
                }

                switch (ruleset) {
                case Pppp.Ruleset.Osu: {
                    PpppNativeOsuDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_OsuDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                            &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                          ClockRate.Value));
                        }

                        PpppStrains* result = null;
                        try {
                            Native.Check(Native.Pppp_OsuDifficultyCalculator_CalculateStrains(calculator.handle,
                                                                                              modsPointer, &result));

                            return OsuStrainsFrom(result);
                        } finally {
                            if (result != null) {
                                Native.Pppp_Strains_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Taiko: {
                    PpppNativeTaikoDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_TaikoDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppStrains* result = null;
                        try {
                            Native.Check(Native.Pppp_TaikoDifficultyCalculator_CalculateStrains(calculator.handle,
                                                                                                modsPointer, &result));

                            return TaikoStrainsFrom(result);
                        } finally {
                            if (result != null) {
                                Native.Pppp_Strains_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Catch: {
                    PpppNativeCatchDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_CatchDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppStrains* result = null;
                        try {
                            Native.Check(Native.Pppp_CatchDifficultyCalculator_CalculateStrains(calculator.handle,
                                                                                                modsPointer, &result));

                            return CatchStrainsFrom(result);
                        } finally {
                            if (result != null) {
                                Native.Pppp_Strains_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                case Pppp.Ruleset.Mania: {
                    PpppNativeManiaDifficultyCalculator calculator;
                    Native.Check(Native.Pppp_ManiaDifficultyCalculator_Create(rulesetHandle.Pointer, beatmap.Map,
                                                                              &calculator));
                    GC.KeepAlive(beatmap);
                    try {
                        if (ClockRate.HasValue) {
                            Native.Check(Native.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle,
                                                                                            ClockRate.Value));
                        }

                        PpppStrains* result = null;
                        try {
                            Native.Check(Native.Pppp_ManiaDifficultyCalculator_CalculateStrains(calculator.handle,
                                                                                                modsPointer, &result));

                            return ManiaStrainsFrom(result);
                        } finally {
                            if (result != null) {
                                Native.Pppp_Strains_Destroy(result);
                            }
                        }
                    } finally {
                        Native.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle);
                    }
                }
                default:
                    throw new ArgumentOutOfRangeException("ruleset", "ruleset must be one of 0, 1, 2, 3");
                }
            }
        }

        private static OsuStrains OsuStrainsFrom(PpppStrains* result) {
            double startTime;
            double sectionLength;
            Native.Check(Native.Pppp_Strains_GetStartTime(result, &startTime));
            Native.Check(Native.Pppp_Strains_GetSectionLength(result, &sectionLength));

            return new OsuStrains(startTime, sectionLength,
                                  Native.ReadDoubles(Native.Pppp_Strains_GetOsuAim, result),
                                  Native.ReadDoubles(Native.Pppp_Strains_GetOsuAimNoSliders, result),
                                  Native.ReadDoubles(Native.Pppp_Strains_GetOsuSpeed, result),
                                  Native.ReadDoubles(Native.Pppp_Strains_GetOsuReading, result),
                                  Native.ReadDoubles(Native.Pppp_Strains_GetOsuFlashlight, result));
        }

        private static TaikoStrains TaikoStrainsFrom(PpppStrains* result) {
            double startTime;
            double sectionLength;
            Native.Check(Native.Pppp_Strains_GetStartTime(result, &startTime));
            Native.Check(Native.Pppp_Strains_GetSectionLength(result, &sectionLength));

            return new TaikoStrains(startTime, sectionLength,
                                    Native.ReadDoubles(Native.Pppp_Strains_GetTaikoColour, result),
                                    Native.ReadDoubles(Native.Pppp_Strains_GetTaikoReading, result),
                                    Native.ReadDoubles(Native.Pppp_Strains_GetTaikoRhythm, result),
                                    Native.ReadDoubles(Native.Pppp_Strains_GetTaikoStamina, result),
                                    Native.ReadDoubles(Native.Pppp_Strains_GetTaikoSingleColourStamina, result));
        }

        private static CatchStrains CatchStrainsFrom(PpppStrains* result) {
            double startTime;
            double sectionLength;
            Native.Check(Native.Pppp_Strains_GetStartTime(result, &startTime));
            Native.Check(Native.Pppp_Strains_GetSectionLength(result, &sectionLength));

            return new CatchStrains(startTime, sectionLength,
                                    Native.ReadDoubles(Native.Pppp_Strains_GetCatchMovement, result));
        }

        private static ManiaStrains ManiaStrainsFrom(PpppStrains* result) {
            double startTime;
            double sectionLength;
            Native.Check(Native.Pppp_Strains_GetStartTime(result, &startTime));
            Native.Check(Native.Pppp_Strains_GetSectionLength(result, &sectionLength));

            return new ManiaStrains(startTime, sectionLength,
                                    Native.ReadDoubles(Native.Pppp_Strains_GetManiaStrain, result));
        }

    }
}
