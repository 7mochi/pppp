package pppp

/*
#include "pppp/capi.h"
*/
import "C"

type DifficultyAttributes interface {
	Ruleset() RulesetID
}

// BaseDifficultyAttributes has the common difficulty fields.
type BaseDifficultyAttributes struct {
	StarRating float64
	MaxCombo   int32
}

type OsuDifficultyAttributes struct {
	BaseDifficultyAttributes
	AimDifficulty                float64
	SpeedDifficulty              float64
	ReadingDifficulty            float64
	FlashlightDifficulty         float64
	SliderFactor                 float64
	AimDifficultStrainCount      float64
	SpeedDifficultStrainCount    float64
	ReadingDifficultNoteCount    float64
	AimDifficultSliderCount      float64
	AimTopWeightedSliderFactor   float64
	SpeedTopWeightedSliderFactor float64
	SpeedNoteCount               float64
	HitCircleCount               int32
	SliderCount                  int32
	LargeTickCount               int32
	SpinnerCount                 int32
	NestedScorePerObject         float64
	LegacyScoreBaseMultiplier    float64
	MaximumLegacyComboScore      float64
}

func (*OsuDifficultyAttributes) Ruleset() RulesetID { return RulesetOsu }

type TaikoDifficultyAttributes struct {
	BaseDifficultyAttributes
	MechanicalDifficulty float64
	RhythmDifficulty     float64
	ReadingDifficulty    float64
	ColourDifficulty     float64
	StaminaDifficulty    float64
	MonoStaminaFactor    float64
	ConsistencyFactor    float64
	StaminaTopStrains    float64
}

func (*TaikoDifficultyAttributes) Ruleset() RulesetID { return RulesetTaiko }

type CatchDifficultyAttributes struct {
	BaseDifficultyAttributes
}

func (*CatchDifficultyAttributes) Ruleset() RulesetID { return RulesetCatch }

type ManiaDifficultyAttributes struct {
	BaseDifficultyAttributes
}

func (*ManiaDifficultyAttributes) Ruleset() RulesetID { return RulesetMania }

type PerformanceAttributes interface {
	Ruleset() RulesetID
}

// BasePerformanceAttributes has the common performance fields.
type BasePerformanceAttributes struct {
	Total float64
}

type OsuPerformanceAttributes struct {
	BasePerformanceAttributes
	Aim                          float64
	Speed                        float64
	Accuracy                     float64
	Flashlight                   float64
	Reading                      float64
	EffectiveMissCount           float64
	ComboBasedEstimatedMissCount float64
	ScoreBasedEstimatedMissCount *float64
	AimEstimatedSliderBreaks     float64
	SpeedEstimatedSliderBreaks   float64
	SpeedDeviation               *float64
}

func (*OsuPerformanceAttributes) Ruleset() RulesetID { return RulesetOsu }

type TaikoPerformanceAttributes struct {
	BasePerformanceAttributes
	Difficulty            float64
	Accuracy              float64
	EstimatedUnstableRate *float64
}

func (*TaikoPerformanceAttributes) Ruleset() RulesetID { return RulesetTaiko }

type CatchPerformanceAttributes struct {
	BasePerformanceAttributes
}

func (*CatchPerformanceAttributes) Ruleset() RulesetID { return RulesetCatch }

type ManiaPerformanceAttributes struct {
	BasePerformanceAttributes
	Difficulty float64
}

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
