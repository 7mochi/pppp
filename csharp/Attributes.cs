namespace Pppp {
    /// <summary>Difficulty attributes for one ruleset.</summary>
    public abstract class DifficultyAttributes {
        /// <summary>The ruleset these attributes belong to.</summary>
        public abstract Ruleset Ruleset { get; }

        /// <summary>The combined star rating of all skills.</summary>
        public abstract double StarRating { get; set; }

        /// <summary>The maximum achievable combo.</summary>
        public abstract int MaxCombo { get; set; }
    }

    /// <summary>Difficulty attributes for osu!standard maps.</summary>
    public sealed class OsuDifficultyAttributes : DifficultyAttributes {
        private PpppOsuDifficultyAttributes value;

        internal OsuDifficultyAttributes(PpppOsuDifficultyAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Osu; }
        }

        /// <inheritdoc/>
        public override double StarRating {
            get { return value.star_rating; }
            set { this.value.star_rating = value; }
        }

        /// <inheritdoc/>
        public override int MaxCombo {
            get { return value.max_combo; }
            set { this.value.max_combo = value; }
        }

        /// <summary>The difficulty corresponding to the aim skill.</summary>
        public double AimDifficulty {
            get { return value.aim_difficulty; }
            set { this.value.aim_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the speed skill.</summary>
        public double SpeedDifficulty {
            get { return value.speed_difficulty; }
            set { this.value.speed_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the reading skill.</summary>
        public double ReadingDifficulty {
            get { return value.reading_difficulty; }
            set { this.value.reading_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the flashlight skill.</summary>
        public double FlashlightDifficulty {
            get { return value.flashlight_difficulty; }
            set { this.value.flashlight_difficulty = value; }
        }

        /// <summary>Describes how much of <see cref="AimDifficulty"/> is contributed to by hitcircles or sliders. A value closer to 1.0 indicates most of <see cref="AimDifficulty"/> is contributed by hitcircles. A value closer to 0.0 indicates most of <see cref="AimDifficulty"/> is contributed by sliders.</summary>
        public double SliderFactor {
            get { return value.slider_factor; }
        }

        public double AimDifficultStrainCount {
            get { return value.aim_difficult_strain_count; }
        }

        public double SpeedDifficultStrainCount {
            get { return value.speed_difficult_strain_count; }
        }

        public double ReadingDifficultNoteCount {
            get { return value.reading_difficult_note_count; }
        }

        /// <summary>The number of sliders weighted by difficulty.</summary>
        public double AimDifficultSliderCount {
            get { return value.aim_difficult_slider_count; }
        }

        /// <summary>Describes how much of <see cref="AimDifficultStrainCount"/> is contributed to by hitcircles or sliders. A value closer to 0.0 indicates most of <see cref="AimDifficultStrainCount"/> is contributed by hitcircles. A value closer to Infinity indicates most of <see cref="AimDifficultStrainCount"/> is contributed by sliders.</summary>
        public double AimTopWeightedSliderFactor {
            get { return value.aim_top_weighted_slider_factor; }
        }

        /// <summary>Describes how much of <see cref="SpeedDifficultStrainCount"/> is contributed to by hitcircles or sliders. A value closer to 0.0 indicates most of <see cref="SpeedDifficultStrainCount"/> is contributed by hitcircles. A value closer to Infinity indicates most of <see cref="SpeedDifficultStrainCount"/> is contributed by sliders.</summary>
        public double SpeedTopWeightedSliderFactor {
            get { return value.speed_top_weighted_slider_factor; }
        }

        /// <summary>The number of clickable objects weighted by difficulty.</summary>
        public double SpeedNoteCount {
            get { return value.speed_note_count; }
        }

        /// <summary>The number of hitcircles in the beatmap.</summary>
        public int HitCircleCount {
            get { return value.hit_circle_count; }
        }

        /// <summary>The number of sliders in the beatmap.</summary>
        public int SliderCount {
            get { return value.slider_count; }
        }

        public int LargeTickCount {
            get { return value.large_tick_count; }
        }

        /// <summary>The number of spinners in the beatmap.</summary>
        public int SpinnerCount {
            get { return value.spinner_count; }
        }

        public double NestedScorePerObject {
            get { return value.nested_score_per_object; }
        }

        public double LegacyScoreBaseMultiplier {
            get { return value.legacy_score_base_multiplier; }
        }

        public double MaximumLegacyComboScore {
            get { return value.maximum_legacy_combo_score; }
        }

        internal PpppOsuDifficultyAttributes ToNative() {
            return value;
        }
    }

    /// <summary>Difficulty attributes for osu!taiko maps.</summary>
    public sealed class TaikoDifficultyAttributes : DifficultyAttributes {
        private PpppTaikoDifficultyAttributes value;

        internal TaikoDifficultyAttributes(PpppTaikoDifficultyAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Taiko; }
        }

        /// <inheritdoc/>
        public override double StarRating {
            get { return value.star_rating; }
            set { this.value.star_rating = value; }
        }

        /// <inheritdoc/>
        public override int MaxCombo {
            get { return value.max_combo; }
            set { this.value.max_combo = value; }
        }

        /// <summary>The difficulty corresponding to the mechanical skills in osu!taiko. This includes colour and stamina combined.</summary>
        public double MechanicalDifficulty {
            get { return value.mechanical_difficulty; }
            set { this.value.mechanical_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the rhythm skill.</summary>
        public double RhythmDifficulty {
            get { return value.rhythm_difficulty; }
            set { this.value.rhythm_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the reading skill.</summary>
        public double ReadingDifficulty {
            get { return value.reading_difficulty; }
            set { this.value.reading_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the colour skill.</summary>
        public double ColourDifficulty {
            get { return value.colour_difficulty; }
            set { this.value.colour_difficulty = value; }
        }

        /// <summary>The difficulty corresponding to the stamina skill.</summary>
        public double StaminaDifficulty {
            get { return value.stamina_difficulty; }
            set { this.value.stamina_difficulty = value; }
        }

        /// <summary>The ratio of stamina difficulty from mono-color (single colour) streams to total stamina difficulty.</summary>
        public double MonoStaminaFactor {
            get { return value.mono_stamina_factor; }
        }

        /// <summary>The factor corresponding to the consistency of a map.</summary>
        public double ConsistencyFactor {
            get { return value.consistency_factor; }
        }

        public double StaminaTopStrains {
            get { return value.stamina_top_strains; }
        }

        internal PpppTaikoDifficultyAttributes ToNative() {
            return value;
        }
    }

    /// <summary>Difficulty attributes for osu!catch maps.</summary>
    public sealed class CatchDifficultyAttributes : DifficultyAttributes {
        private PpppCatchDifficultyAttributes value;

        internal CatchDifficultyAttributes(PpppCatchDifficultyAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Catch; }
        }

        /// <inheritdoc/>
        public override double StarRating {
            get { return value.star_rating; }
            set { this.value.star_rating = value; }
        }

        /// <inheritdoc/>
        public override int MaxCombo {
            get { return value.max_combo; }
            set { this.value.max_combo = value; }
        }

        internal PpppCatchDifficultyAttributes ToNative() {
            return value;
        }
    }

    /// <summary>Difficulty attributes for osu!mania maps.</summary>
    public sealed class ManiaDifficultyAttributes : DifficultyAttributes {
        private PpppManiaDifficultyAttributes value;

        internal ManiaDifficultyAttributes(PpppManiaDifficultyAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Mania; }
        }

        /// <inheritdoc/>
        public override double StarRating {
            get { return value.star_rating; }
            set { this.value.star_rating = value; }
        }

        /// <inheritdoc/>
        public override int MaxCombo {
            get { return value.max_combo; }
            set { this.value.max_combo = value; }
        }

        internal PpppManiaDifficultyAttributes ToNative() {
            return value;
        }
    }

    /// <summary>A difficulty result with its timestamp.</summary>
    public sealed class TimedDifficultyAttributes {
        private readonly double time;
        private readonly DifficultyAttributes attributes;

        internal TimedDifficultyAttributes(double time, DifficultyAttributes attributes) {
            this.time = time;
            this.attributes = attributes;
        }

        /// <summary>The time of this result.</summary>
        public double Time {
            get { return time; }
        }

        /// <summary>The difficulty attributes at <see cref="Time"/>.</summary>
        public DifficultyAttributes Attributes {
            get { return attributes; }
        }
    }

    /// <summary>The per-mode performance attributes, tagged by ruleset.</summary>
    public abstract class PerformanceAttributes {
        /// <summary>The ruleset these attributes belong to.</summary>
        public abstract Ruleset Ruleset { get; }

        /// <summary>Calculated score performance points.</summary>
        public abstract double Total { get; }
    }

    /// <summary>Performance attributes for osu!standard scores.</summary>
    public sealed class OsuPerformanceAttributes : PerformanceAttributes {
        private readonly PpppOsuPerformanceAttributes value;

        internal OsuPerformanceAttributes(PpppOsuPerformanceAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Osu; }
        }

        /// <inheritdoc/>
        public override double Total {
            get { return value.total; }
        }

        /// <summary>The performance value of the aim skill.</summary>
        public double Aim {
            get { return value.aim; }
        }

        /// <summary>The performance value of the speed skill.</summary>
        public double Speed {
            get { return value.speed; }
        }

        /// <summary>The performance value of accuracy.</summary>
        public double Accuracy {
            get { return value.accuracy; }
        }

        /// <summary>The performance value of the flashlight skill.</summary>
        public double Flashlight {
            get { return value.flashlight; }
        }

        /// <summary>The performance value of the reading skill.</summary>
        public double Reading {
            get { return value.reading; }
        }

        /// <summary>The effective miss count.</summary>
        public double EffectiveMissCount {
            get { return value.effective_miss_count; }
        }

        /// <summary>The estimated miss count based on combo.</summary>
        public double ComboBasedEstimatedMissCount {
            get { return value.combo_based_estimated_miss_count; }
        }

        /// <summary>The estimated miss count based on score.</summary>
        public double? ScoreBasedEstimatedMissCount {
            get {
                return value.score_based_estimated_miss_count.has_value != 0
                           ? (double?)value.score_based_estimated_miss_count.value
                           : null;
            }
        }

        /// <summary>The estimated slider breaks from the aim skill.</summary>
        public double AimEstimatedSliderBreaks {
            get { return value.aim_estimated_slider_breaks; }
        }

        /// <summary>The estimated slider breaks from the speed skill.</summary>
        public double SpeedEstimatedSliderBreaks {
            get { return value.speed_estimated_slider_breaks; }
        }

        /// <summary>The estimated speed deviation.</summary>
        public double? SpeedDeviation {
            get {
                return value.speed_deviation.has_value != 0 ? (double?)value.speed_deviation.value : null;
            }
        }
    }

    /// <summary>Performance attributes for osu!taiko scores.</summary>
    public sealed class TaikoPerformanceAttributes : PerformanceAttributes {
        private readonly PpppTaikoPerformanceAttributes value;

        internal TaikoPerformanceAttributes(PpppTaikoPerformanceAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Taiko; }
        }

        /// <inheritdoc/>
        public override double Total {
            get { return value.total; }
        }

        /// <summary>The performance value of difficulty.</summary>
        public double Difficulty {
            get { return value.difficulty; }
        }

        /// <summary>The performance value of accuracy.</summary>
        public double Accuracy {
            get { return value.accuracy; }
        }

        /// <summary>The estimated unstable rate.</summary>
        public double? EstimatedUnstableRate {
            get {
                return value.estimated_unstable_rate.has_value != 0
                           ? (double?)value.estimated_unstable_rate.value
                           : null;
            }
        }
    }

    /// <summary>Performance attributes for osu!catch scores.</summary>
    public sealed class CatchPerformanceAttributes : PerformanceAttributes {
        private readonly PpppCatchPerformanceAttributes value;

        internal CatchPerformanceAttributes(PpppCatchPerformanceAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Catch; }
        }

        /// <inheritdoc/>
        public override double Total {
            get { return value.total; }
        }
    }

    /// <summary>Performance attributes for osu!mania scores.</summary>
    public sealed class ManiaPerformanceAttributes : PerformanceAttributes {
        private readonly PpppManiaPerformanceAttributes value;

        internal ManiaPerformanceAttributes(PpppManiaPerformanceAttributes value) {
            this.value = value;
        }

        /// <inheritdoc/>
        public override Ruleset Ruleset {
            get { return Ruleset.Mania; }
        }

        /// <inheritdoc/>
        public override double Total {
            get { return value.total; }
        }

        /// <summary>The performance value of difficulty.</summary>
        public double Difficulty {
            get { return value.difficulty; }
        }
    }
}
