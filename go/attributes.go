package pppp

/*
#include "pppp/capi.h"
*/
import "C"

// DifficultyAttributes is implemented by the per-mode difficulty attributes.
type DifficultyAttributes interface {
	// Ruleset returns the ruleset these attributes belong to.
	Ruleset() RulesetID
}

// BaseDifficultyAttributes has the common difficulty fields.
type BaseDifficultyAttributes struct {
	// StarRating is the combined star rating of all skills.
	StarRating float64
	// MaxCombo is the maximum achievable combo.
	MaxCombo int32
}

// OsuDifficultyAttributes contains difficulty attributes for osu!standard maps.
type OsuDifficultyAttributes struct {
	BaseDifficultyAttributes
	// AimDifficulty is the difficulty corresponding to the aim skill.
	AimDifficulty float64
	// SpeedDifficulty is the difficulty corresponding to the speed skill.
	SpeedDifficulty float64
	// ReadingDifficulty is the difficulty corresponding to the reading skill.
	ReadingDifficulty float64
	// FlashlightDifficulty is the difficulty corresponding to the flashlight skill.
	FlashlightDifficulty float64
	// SliderFactor describes how much of AimDifficulty is contributed to by hitcircles or sliders.
	// A value closer to 1.0 indicates most of AimDifficulty is contributed by hitcircles.
	// A value closer to 0.0 indicates most of AimDifficulty is contributed by sliders.
	SliderFactor              float64
	AimDifficultStrainCount   float64
	SpeedDifficultStrainCount float64
	ReadingDifficultNoteCount float64
	// AimDifficultSliderCount is the number of sliders weighted by difficulty.
	AimDifficultSliderCount float64
	// AimTopWeightedSliderFactor describes how much of AimDifficultStrainCount is contributed to by hitcircles or sliders.
	// A value closer to 0.0 indicates most of AimDifficultStrainCount is contributed by hitcircles.
	// A value closer to Infinity indicates most of AimDifficultStrainCount is contributed by sliders.
	AimTopWeightedSliderFactor float64
	// SpeedTopWeightedSliderFactor describes how much of SpeedDifficultStrainCount is contributed to by hitcircles or sliders.
	// A value closer to 0.0 indicates most of SpeedDifficultStrainCount is contributed by hitcircles.
	// A value closer to Infinity indicates most of SpeedDifficultStrainCount is contributed by sliders.
	SpeedTopWeightedSliderFactor float64
	// SpeedNoteCount is the number of clickable objects weighted by difficulty.
	SpeedNoteCount float64
	// HitCircleCount is the number of hitcircles in the beatmap.
	HitCircleCount int32
	// SliderCount is the number of sliders in the beatmap.
	SliderCount    int32
	LargeTickCount int32
	// SpinnerCount is the number of spinners in the beatmap.
	SpinnerCount              int32
	NestedScorePerObject      float64
	LegacyScoreBaseMultiplier float64
	MaximumLegacyComboScore   float64
}

// Ruleset returns RulesetOsu.
func (*OsuDifficultyAttributes) Ruleset() RulesetID { return RulesetOsu }

// TaikoDifficultyAttributes contains difficulty attributes for osu!taiko maps.
type TaikoDifficultyAttributes struct {
	BaseDifficultyAttributes
	// MechanicalDifficulty is the difficulty corresponding to the mechanical skills in osu!taiko.
	// This includes colour and stamina combined.
	MechanicalDifficulty float64
	// RhythmDifficulty is the difficulty corresponding to the rhythm skill.
	RhythmDifficulty float64
	// ReadingDifficulty is the difficulty corresponding to the reading skill.
	ReadingDifficulty float64
	// ColourDifficulty is the difficulty corresponding to the colour skill.
	ColourDifficulty float64
	// StaminaDifficulty is the difficulty corresponding to the stamina skill.
	StaminaDifficulty float64
	// MonoStaminaFactor is the ratio of stamina difficulty from mono-color (single colour) streams to total stamina difficulty.
	MonoStaminaFactor float64
	// ConsistencyFactor is the factor corresponding to the consistency of a map.
	ConsistencyFactor float64
	StaminaTopStrains float64
}

// Ruleset returns RulesetTaiko.
func (*TaikoDifficultyAttributes) Ruleset() RulesetID { return RulesetTaiko }

// CatchDifficultyAttributes contains difficulty attributes for osu!catch maps.
type CatchDifficultyAttributes struct {
	BaseDifficultyAttributes
}

// Ruleset returns RulesetCatch.
func (*CatchDifficultyAttributes) Ruleset() RulesetID { return RulesetCatch }

// ManiaDifficultyAttributes contains difficulty attributes for osu!mania maps.
type ManiaDifficultyAttributes struct {
	BaseDifficultyAttributes
}

// Ruleset returns RulesetMania.
func (*ManiaDifficultyAttributes) Ruleset() RulesetID { return RulesetMania }

// PerformanceAttributes is implemented by the per-mode performance attributes.
type PerformanceAttributes interface {
	// Ruleset returns the ruleset these attributes belong to.
	Ruleset() RulesetID
}

// BasePerformanceAttributes has the common performance fields.
type BasePerformanceAttributes struct {
	// Total is the calculated score performance points.
	Total float64
}

// OsuPerformanceAttributes contains performance attributes for osu!standard scores.
type OsuPerformanceAttributes struct {
	BasePerformanceAttributes
	// Aim is the performance value of the aim skill.
	Aim float64
	// Speed is the performance value of the speed skill.
	Speed float64
	// Accuracy is the performance value of accuracy.
	Accuracy float64
	// Flashlight is the performance value of the flashlight skill.
	Flashlight float64
	// Reading is the performance value of the reading skill.
	Reading float64
	// EffectiveMissCount is the effective miss count.
	EffectiveMissCount float64
	// ComboBasedEstimatedMissCount is the estimated miss count based on combo.
	ComboBasedEstimatedMissCount float64
	// ScoreBasedEstimatedMissCount is the estimated miss count based on score.
	ScoreBasedEstimatedMissCount *float64
	// AimEstimatedSliderBreaks is the estimated slider breaks from the aim skill.
	AimEstimatedSliderBreaks float64
	// SpeedEstimatedSliderBreaks is the estimated slider breaks from the speed skill.
	SpeedEstimatedSliderBreaks float64
	// SpeedDeviation is the estimated speed deviation.
	SpeedDeviation *float64
}

// Ruleset returns RulesetOsu.
func (*OsuPerformanceAttributes) Ruleset() RulesetID { return RulesetOsu }

// TaikoPerformanceAttributes contains performance attributes for osu!taiko scores.
type TaikoPerformanceAttributes struct {
	BasePerformanceAttributes
	// Difficulty is the performance value of difficulty.
	Difficulty float64
	// Accuracy is the performance value of accuracy.
	Accuracy float64
	// EstimatedUnstableRate is the estimated unstable rate.
	EstimatedUnstableRate *float64
}

// Ruleset returns RulesetTaiko.
func (*TaikoPerformanceAttributes) Ruleset() RulesetID { return RulesetTaiko }

// CatchPerformanceAttributes contains performance attributes for osu!catch scores.
type CatchPerformanceAttributes struct {
	BasePerformanceAttributes
}

// Ruleset returns RulesetCatch.
func (*CatchPerformanceAttributes) Ruleset() RulesetID { return RulesetCatch }

// ManiaPerformanceAttributes contains performance attributes for osu!mania scores.
type ManiaPerformanceAttributes struct {
	BasePerformanceAttributes
	// Difficulty is the performance value of difficulty.
	Difficulty float64
}

// Ruleset returns RulesetMania.
func (*ManiaPerformanceAttributes) Ruleset() RulesetID { return RulesetMania }

func optionalDouble(value C.PpppOptionalDouble) *float64 {
	if value.has_value == 0 {
		return nil
	}

	result := float64(value.value)
	return &result
}

func osuDifficultyFromNative(native C.PpppOsuDifficultyAttributes) *OsuDifficultyAttributes {
	return &OsuDifficultyAttributes{
		BaseDifficultyAttributes: BaseDifficultyAttributes{
			StarRating: float64(native.star_rating),
			MaxCombo:   int32(native.max_combo),
		},
		AimDifficulty:                float64(native.aim_difficulty),
		SpeedDifficulty:              float64(native.speed_difficulty),
		ReadingDifficulty:            float64(native.reading_difficulty),
		FlashlightDifficulty:         float64(native.flashlight_difficulty),
		SliderFactor:                 float64(native.slider_factor),
		AimDifficultStrainCount:      float64(native.aim_difficult_strain_count),
		SpeedDifficultStrainCount:    float64(native.speed_difficult_strain_count),
		ReadingDifficultNoteCount:    float64(native.reading_difficult_note_count),
		AimDifficultSliderCount:      float64(native.aim_difficult_slider_count),
		AimTopWeightedSliderFactor:   float64(native.aim_top_weighted_slider_factor),
		SpeedTopWeightedSliderFactor: float64(native.speed_top_weighted_slider_factor),
		SpeedNoteCount:               float64(native.speed_note_count),
		HitCircleCount:               int32(native.hit_circle_count),
		SliderCount:                  int32(native.slider_count),
		LargeTickCount:               int32(native.large_tick_count),
		SpinnerCount:                 int32(native.spinner_count),
		NestedScorePerObject:         float64(native.nested_score_per_object),
		LegacyScoreBaseMultiplier:    float64(native.legacy_score_base_multiplier),
		MaximumLegacyComboScore:      float64(native.maximum_legacy_combo_score),
	}
}

func taikoDifficultyFromNative(native C.PpppTaikoDifficultyAttributes) *TaikoDifficultyAttributes {
	return &TaikoDifficultyAttributes{
		BaseDifficultyAttributes: BaseDifficultyAttributes{
			StarRating: float64(native.star_rating),
			MaxCombo:   int32(native.max_combo),
		},
		MechanicalDifficulty: float64(native.mechanical_difficulty),
		RhythmDifficulty:     float64(native.rhythm_difficulty),
		ReadingDifficulty:    float64(native.reading_difficulty),
		ColourDifficulty:     float64(native.colour_difficulty),
		StaminaDifficulty:    float64(native.stamina_difficulty),
		MonoStaminaFactor:    float64(native.mono_stamina_factor),
		ConsistencyFactor:    float64(native.consistency_factor),
		StaminaTopStrains:    float64(native.stamina_top_strains),
	}
}

func catchDifficultyFromNative(native C.PpppCatchDifficultyAttributes) *CatchDifficultyAttributes {
	return &CatchDifficultyAttributes{
		BaseDifficultyAttributes: BaseDifficultyAttributes{
			StarRating: float64(native.star_rating),
			MaxCombo:   int32(native.max_combo),
		},
	}
}

func maniaDifficultyFromNative(native C.PpppManiaDifficultyAttributes) *ManiaDifficultyAttributes {
	return &ManiaDifficultyAttributes{
		BaseDifficultyAttributes: BaseDifficultyAttributes{
			StarRating: float64(native.star_rating),
			MaxCombo:   int32(native.max_combo),
		},
	}
}

func osuDifficultyToNative(attributes *OsuDifficultyAttributes) C.PpppOsuDifficultyAttributes {
	var native C.PpppOsuDifficultyAttributes
	native.star_rating = C.double(attributes.StarRating)
	native.max_combo = C.PpppInt32(attributes.MaxCombo)
	native.aim_difficulty = C.double(attributes.AimDifficulty)
	native.speed_difficulty = C.double(attributes.SpeedDifficulty)
	native.reading_difficulty = C.double(attributes.ReadingDifficulty)
	native.flashlight_difficulty = C.double(attributes.FlashlightDifficulty)
	native.slider_factor = C.double(attributes.SliderFactor)
	native.aim_difficult_strain_count = C.double(attributes.AimDifficultStrainCount)
	native.speed_difficult_strain_count = C.double(attributes.SpeedDifficultStrainCount)
	native.reading_difficult_note_count = C.double(attributes.ReadingDifficultNoteCount)
	native.aim_difficult_slider_count = C.double(attributes.AimDifficultSliderCount)
	native.aim_top_weighted_slider_factor = C.double(attributes.AimTopWeightedSliderFactor)
	native.speed_top_weighted_slider_factor = C.double(attributes.SpeedTopWeightedSliderFactor)
	native.speed_note_count = C.double(attributes.SpeedNoteCount)
	native.hit_circle_count = C.PpppInt32(attributes.HitCircleCount)
	native.slider_count = C.PpppInt32(attributes.SliderCount)
	native.large_tick_count = C.PpppInt32(attributes.LargeTickCount)
	native.spinner_count = C.PpppInt32(attributes.SpinnerCount)
	native.nested_score_per_object = C.double(attributes.NestedScorePerObject)
	native.legacy_score_base_multiplier = C.double(attributes.LegacyScoreBaseMultiplier)
	native.maximum_legacy_combo_score = C.double(attributes.MaximumLegacyComboScore)

	return native
}

func taikoDifficultyToNative(attributes *TaikoDifficultyAttributes) C.PpppTaikoDifficultyAttributes {
	var native C.PpppTaikoDifficultyAttributes
	native.star_rating = C.double(attributes.StarRating)
	native.max_combo = C.PpppInt32(attributes.MaxCombo)
	native.mechanical_difficulty = C.double(attributes.MechanicalDifficulty)
	native.rhythm_difficulty = C.double(attributes.RhythmDifficulty)
	native.reading_difficulty = C.double(attributes.ReadingDifficulty)
	native.colour_difficulty = C.double(attributes.ColourDifficulty)
	native.stamina_difficulty = C.double(attributes.StaminaDifficulty)
	native.mono_stamina_factor = C.double(attributes.MonoStaminaFactor)
	native.consistency_factor = C.double(attributes.ConsistencyFactor)
	native.stamina_top_strains = C.double(attributes.StaminaTopStrains)

	return native
}

func catchDifficultyToNative(attributes *CatchDifficultyAttributes) C.PpppCatchDifficultyAttributes {
	var native C.PpppCatchDifficultyAttributes
	native.star_rating = C.double(attributes.StarRating)
	native.max_combo = C.PpppInt32(attributes.MaxCombo)

	return native
}

func maniaDifficultyToNative(attributes *ManiaDifficultyAttributes) C.PpppManiaDifficultyAttributes {
	var native C.PpppManiaDifficultyAttributes
	native.star_rating = C.double(attributes.StarRating)
	native.max_combo = C.PpppInt32(attributes.MaxCombo)

	return native
}

func osuPerformanceFromNative(native C.PpppOsuPerformanceAttributes) *OsuPerformanceAttributes {
	return &OsuPerformanceAttributes{
		BasePerformanceAttributes:    BasePerformanceAttributes{Total: float64(native.total)},
		Aim:                          float64(native.aim),
		Speed:                        float64(native.speed),
		Accuracy:                     float64(native.accuracy),
		Flashlight:                   float64(native.flashlight),
		Reading:                      float64(native.reading),
		EffectiveMissCount:           float64(native.effective_miss_count),
		ComboBasedEstimatedMissCount: float64(native.combo_based_estimated_miss_count),
		ScoreBasedEstimatedMissCount: optionalDouble(native.score_based_estimated_miss_count),
		AimEstimatedSliderBreaks:     float64(native.aim_estimated_slider_breaks),
		SpeedEstimatedSliderBreaks:   float64(native.speed_estimated_slider_breaks),
		SpeedDeviation:               optionalDouble(native.speed_deviation),
	}
}

func taikoPerformanceFromNative(native C.PpppTaikoPerformanceAttributes) *TaikoPerformanceAttributes {
	return &TaikoPerformanceAttributes{
		BasePerformanceAttributes: BasePerformanceAttributes{Total: float64(native.total)},
		Difficulty:                float64(native.difficulty),
		Accuracy:                  float64(native.accuracy),
		EstimatedUnstableRate:     optionalDouble(native.estimated_unstable_rate),
	}
}

func catchPerformanceFromNative(native C.PpppCatchPerformanceAttributes) *CatchPerformanceAttributes {
	return &CatchPerformanceAttributes{
		BasePerformanceAttributes: BasePerformanceAttributes{Total: float64(native.total)},
	}
}

func maniaPerformanceFromNative(native C.PpppManiaPerformanceAttributes) *ManiaPerformanceAttributes {
	return &ManiaPerformanceAttributes{
		BasePerformanceAttributes: BasePerformanceAttributes{Total: float64(native.total)},
		Difficulty:                float64(native.difficulty),
	}
}
