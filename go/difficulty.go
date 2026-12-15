package pppp

/*
#include "pppp/capi.h"
*/
import "C"

import (
	"fmt"
	"runtime"
)

// Difficulty is the settings for a difficulty calculation.
type Difficulty struct {
	// Mods specifies mods.
	Mods *Mods
	// Ruleset calculates for this ruleset instead of the beatmap's own mode.
	Ruleset *RulesetID
	// ClockRate adjusts the clock rate used in the calculation.
	ClockRate *float64
	// Classic adds the classic mod.
	Classic bool
}

// DifficultySummary is a star rating and maximum combo.
type DifficultySummary struct {
	// StarRating is the calculated star rating.
	StarRating float64
	// MaxCombo is the maximum achievable combo.
	MaxCombo int32
}

// TimedDifficultyAttributes is difficulty attributes at a time.
type TimedDifficultyAttributes struct {
	// Time is the time of this result.
	Time float64
	// Attributes are the difficulty attributes at Time.
	Attributes DifficultyAttributes
}

// Calculate performs the difficulty calculation.
func (d Difficulty) Calculate(beatmap *Beatmap) (DifficultyAttributes, error) {
	if err := checkInputs(beatmap, d.Mods); err != nil {
		return nil, err
	}

	id := d.rulesetFor(beatmap)
	ruleset, err := createNativeRuleset(id)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	mods, closeMods, err := prepareMods(d.Mods, d.Classic)
	if err != nil {
		return nil, err
	}
	defer closeMods()

	switch id {
	case RulesetOsu:
		var calculator C.PpppNativeOsuDifficultyCalculator
		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		var native C.PpppOsuDifficultyAttributes
		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Calculate(calculator.handle, mods, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(d.Mods)

		return osuDifficultyFromNative(native), nil

	case RulesetTaiko:
		var calculator C.PpppNativeTaikoDifficultyCalculator
		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		var native C.PpppTaikoDifficultyAttributes
		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_Calculate(calculator.handle, mods, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(d.Mods)

		return taikoDifficultyFromNative(native), nil

	case RulesetCatch:
		var calculator C.PpppNativeCatchDifficultyCalculator
		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		var native C.PpppCatchDifficultyAttributes
		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_Calculate(calculator.handle, mods, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(d.Mods)

		return catchDifficultyFromNative(native), nil

	case RulesetMania:
		var calculator C.PpppNativeManiaDifficultyCalculator
		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		var native C.PpppManiaDifficultyAttributes
		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_Calculate(calculator.handle, mods, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(d.Mods)

		return maniaDifficultyFromNative(native), nil

	default:
		return nil, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}
}

// CalculateSummary calculates only stars and maximum combo.
func (d Difficulty) CalculateSummary(beatmap *Beatmap) (DifficultySummary, error) {
	if err := checkInputs(beatmap, d.Mods); err != nil {
		return DifficultySummary{}, err
	}

	id := d.rulesetFor(beatmap)
	ruleset, err := createNativeRuleset(id)
	if err != nil {
		return DifficultySummary{}, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	mods, closeMods, err := prepareMods(d.Mods, d.Classic)
	if err != nil {
		return DifficultySummary{}, err
	}
	defer closeMods()

	var stars C.double
	var maxCombo C.PpppInt32

	switch id {
	case RulesetOsu:
		var calculator C.PpppNativeOsuDifficultyCalculator
		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return DifficultySummary{}, err
		}
		defer C.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return DifficultySummary{}, err
		}

		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_CalculateSummary(calculator.handle, mods, &stars, &maxCombo)); err != nil {
			return DifficultySummary{}, err
		}

	case RulesetTaiko:
		var calculator C.PpppNativeTaikoDifficultyCalculator
		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return DifficultySummary{}, err
		}
		defer C.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return DifficultySummary{}, err
		}

		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_CalculateSummary(calculator.handle, mods, &stars, &maxCombo)); err != nil {
			return DifficultySummary{}, err
		}

	case RulesetCatch:
		var calculator C.PpppNativeCatchDifficultyCalculator
		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return DifficultySummary{}, err
		}
		defer C.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return DifficultySummary{}, err
		}

		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_CalculateSummary(calculator.handle, mods, &stars, &maxCombo)); err != nil {
			return DifficultySummary{}, err
		}

	case RulesetMania:
		var calculator C.PpppNativeManiaDifficultyCalculator
		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return DifficultySummary{}, err
		}
		defer C.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return DifficultySummary{}, err
		}

		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_CalculateSummary(calculator.handle, mods, &stars, &maxCombo)); err != nil {
			return DifficultySummary{}, err
		}

	default:
		return DifficultySummary{}, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}

	runtime.KeepAlive(beatmap)
	runtime.KeepAlive(d.Mods)

	return DifficultySummary{StarRating: float64(stars), MaxCombo: int32(maxCombo)}, nil
}

// CalculateTimed calculates difficulty attributes after each object.
func (d Difficulty) CalculateTimed(beatmap *Beatmap) ([]TimedDifficultyAttributes, error) {
	if err := checkInputs(beatmap, d.Mods); err != nil {
		return nil, err
	}

	id := d.rulesetFor(beatmap)
	ruleset, err := createNativeRuleset(id)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	mods, closeMods, err := prepareMods(d.Mods, d.Classic)
	if err != nil {
		return nil, err
	}
	defer closeMods()

	var result *C.PpppTimedResult

	switch id {
	case RulesetOsu:
		var calculator C.PpppNativeOsuDifficultyCalculator
		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_CalculateTimed(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	case RulesetTaiko:
		var calculator C.PpppNativeTaikoDifficultyCalculator
		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_CalculateTimed(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	case RulesetCatch:
		var calculator C.PpppNativeCatchDifficultyCalculator
		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_CalculateTimed(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	case RulesetMania:
		var calculator C.PpppNativeManiaDifficultyCalculator
		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_CalculateTimed(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	default:
		return nil, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}

	defer C.Pppp_TimedResult_Destroy(result)

	runtime.KeepAlive(beatmap)
	runtime.KeepAlive(d.Mods)

	return readTimedUnchecked(result, id)
}

func readTimedUnchecked(result *C.PpppTimedResult, id RulesetID) ([]TimedDifficultyAttributes, error) {
	var count C.PpppInt32
	_ = C.Pppp_TimedResult_GetCount(result, &count)
	if count == 0 {
		return []TimedDifficultyAttributes{}, nil
	}

	entries := make([]TimedDifficultyAttributes, 0, int(count))
	size := count

	switch id {
	case RulesetOsu:
		buffer := make([]C.PpppTimedOsuDifficultyAttributes, int(count))
		_ = C.Pppp_TimedResult_GetOsu(result, &buffer[0], &size)
		for i := 0; i < int(size); i++ {
			entries = append(entries, TimedDifficultyAttributes{
				Time:       float64(buffer[i].time),
				Attributes: osuDifficultyFromNative(buffer[i].attributes),
			})
		}

	case RulesetTaiko:
		buffer := make([]C.PpppTimedTaikoDifficultyAttributes, int(count))
		_ = C.Pppp_TimedResult_GetTaiko(result, &buffer[0], &size)
		for i := 0; i < int(size); i++ {
			entries = append(entries, TimedDifficultyAttributes{
				Time:       float64(buffer[i].time),
				Attributes: taikoDifficultyFromNative(buffer[i].attributes),
			})
		}

	case RulesetCatch:
		buffer := make([]C.PpppTimedCatchDifficultyAttributes, int(count))
		_ = C.Pppp_TimedResult_GetCatch(result, &buffer[0], &size)
		for i := 0; i < int(size); i++ {
			entries = append(entries, TimedDifficultyAttributes{
				Time:       float64(buffer[i].time),
				Attributes: catchDifficultyFromNative(buffer[i].attributes),
			})
		}

	case RulesetMania:
		buffer := make([]C.PpppTimedManiaDifficultyAttributes, int(count))
		_ = C.Pppp_TimedResult_GetMania(result, &buffer[0], &size)
		for i := 0; i < int(size); i++ {
			entries = append(entries, TimedDifficultyAttributes{
				Time:       float64(buffer[i].time),
				Attributes: maniaDifficultyFromNative(buffer[i].attributes),
			})
		}

	default:
		return nil, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}

	return entries, nil
}

// CalculateStrains calculates the strain series.
func (d Difficulty) CalculateStrains(beatmap *Beatmap) (Strains, error) {
	if err := checkInputs(beatmap, d.Mods); err != nil {
		return nil, err
	}

	id := d.rulesetFor(beatmap)
	ruleset, err := createNativeRuleset(id)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	mods, closeMods, err := prepareMods(d.Mods, d.Classic)
	if err != nil {
		return nil, err
	}
	defer closeMods()

	var result *C.PpppStrains

	switch id {
	case RulesetOsu:
		var calculator C.PpppNativeOsuDifficultyCalculator
		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_OsuDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_CalculateStrains(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	case RulesetTaiko:
		var calculator C.PpppNativeTaikoDifficultyCalculator
		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_TaikoDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_CalculateStrains(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	case RulesetCatch:
		var calculator C.PpppNativeCatchDifficultyCalculator
		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_CatchDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_CalculateStrains(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	case RulesetMania:
		var calculator C.PpppNativeManiaDifficultyCalculator
		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle)

		if err := d.applyClockRate(func(rate C.double) C.PpppErrorCode {
			return C.Pppp_ManiaDifficultyCalculator_SetClockRate(calculator.handle, rate)
		}); err != nil {
			return nil, err
		}

		if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_CalculateStrains(calculator.handle, mods, &result)); err != nil {
			return nil, err
		}

	default:
		return nil, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}

	defer C.Pppp_Strains_Destroy(result)

	runtime.KeepAlive(beatmap)
	runtime.KeepAlive(d.Mods)

	return readStrainsUnchecked(result)
}

func readStrainsUnchecked(result *C.PpppStrains) (Strains, error) {
	var id C.PpppInt32
	_ = C.Pppp_Strains_GetRuleset(result, &id)

	var start, sectionLength C.double
	_ = C.Pppp_Strains_GetStartTime(result, &start)
	_ = C.Pppp_Strains_GetSectionLength(result, &sectionLength)

	base := StrainsBase{StartTime: float64(start), SectionLength: float64(sectionLength)}
	switch RulesetID(id) {
	case RulesetOsu:
		return &OsuStrains{
			StrainsBase: base,
			Aim: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetOsuAim(result, buffer, size)
			}),
			AimNoSliders: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetOsuAimNoSliders(result, buffer, size)
			}),
			Speed: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetOsuSpeed(result, buffer, size)
			}),
			Reading: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetOsuReading(result, buffer, size)
			}),
			Flashlight: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetOsuFlashlight(result, buffer, size)
			}),
		}, nil

	case RulesetTaiko:
		return &TaikoStrains{
			StrainsBase: base,
			Colour: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetTaikoColour(result, buffer, size)
			}),
			Reading: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetTaikoReading(result, buffer, size)
			}),
			Rhythm: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetTaikoRhythm(result, buffer, size)
			}),
			Stamina: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetTaikoStamina(result, buffer, size)
			}),
			SingleColourStamina: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetTaikoSingleColourStamina(result, buffer, size)
			}),
		}, nil

	case RulesetCatch:
		return &CatchStrains{
			StrainsBase: base,
			Movement: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetCatchMovement(result, buffer, size)
			}),
		}, nil

	case RulesetMania:
		return &ManiaStrains{
			StrainsBase: base,
			Strain: readDoublesUnchecked(func(buffer *C.double, size *C.PpppInt32) C.PpppErrorCode {
				return C.Pppp_Strains_GetManiaStrain(result, buffer, size)
			}),
		}, nil

	default:
		return nil, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}
}

// CalculateOsuVisibilityStarRatings calculates osu! visibility star ratings (NM, HD, FL and HDFL).
func (d Difficulty) CalculateOsuVisibilityStarRatings(beatmap *Beatmap, baseMods uint32) ([]float64, error) {
	if err := beatmap.checkOpen(); err != nil {
		return nil, err
	}

	ruleset, err := createNativeRuleset(RulesetOsu)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	var calculator C.PpppNativeOsuDifficultyCalculator
	if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
		return nil, err
	}
	defer C.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle)

	runtime.KeepAlive(beatmap)
	return readFixedDoublesUnchecked(4, func(buffer *C.double) C.PpppErrorCode {
		return C.Pppp_OsuDifficultyCalculator_CalculateVisibilityStarRatings(calculator.handle, C.PpppUint32(baseMods), buffer)
	}), nil
}

// CalculateOsuRateVisibilityStarRatings calculates osu! rate and visibility star ratings (NM, HD, FL and HDFL for NM, DT and HT).
func (d Difficulty) CalculateOsuRateVisibilityStarRatings(beatmap *Beatmap, difficultyMod uint32) ([]float64, error) {
	if err := beatmap.checkOpen(); err != nil {
		return nil, err
	}

	ruleset, err := createNativeRuleset(RulesetOsu)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	var calculator C.PpppNativeOsuDifficultyCalculator
	if err := errorFromStatus(C.Pppp_OsuDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
		return nil, err
	}
	defer C.Pppp_OsuDifficultyCalculator_Destroy(calculator.handle)

	runtime.KeepAlive(beatmap)
	return readFixedDoublesUnchecked(12, func(buffer *C.double) C.PpppErrorCode {
		return C.Pppp_OsuDifficultyCalculator_CalculateRateVisibilityStarRatings(calculator.handle, C.PpppUint32(difficultyMod), buffer)
	}), nil
}

// CalculateManiaRateStarRatings calculates mania rate star ratings (NM, DT and HT).
func (d Difficulty) CalculateManiaRateStarRatings(beatmap *Beatmap, keyMod uint32) ([]float64, error) {
	if err := beatmap.checkOpen(); err != nil {
		return nil, err
	}

	ruleset, err := createNativeRuleset(RulesetMania)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	var calculator C.PpppNativeManiaDifficultyCalculator
	if err := errorFromStatus(C.Pppp_ManiaDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
		return nil, err
	}
	defer C.Pppp_ManiaDifficultyCalculator_Destroy(calculator.handle)

	runtime.KeepAlive(beatmap)
	return readFixedDoublesUnchecked(3, func(buffer *C.double) C.PpppErrorCode {
		return C.Pppp_ManiaDifficultyCalculator_CalculateRateStarRatings(calculator.handle, C.PpppUint32(keyMod), buffer)
	}), nil
}

// CalculateTaikoModGroupStarRatings calculates taiko mod group star ratings (NM/EZ/HR and NM/DT/HT groups).
func (d Difficulty) CalculateTaikoModGroupStarRatings(beatmap *Beatmap) ([]float64, error) {
	if err := beatmap.checkOpen(); err != nil {
		return nil, err
	}

	ruleset, err := createNativeRuleset(RulesetTaiko)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	var calculator C.PpppNativeTaikoDifficultyCalculator
	if err := errorFromStatus(C.Pppp_TaikoDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
		return nil, err
	}
	defer C.Pppp_TaikoDifficultyCalculator_Destroy(calculator.handle)

	runtime.KeepAlive(beatmap)
	return readFixedDoublesUnchecked(9, func(buffer *C.double) C.PpppErrorCode {
		return C.Pppp_TaikoDifficultyCalculator_CalculateModGroupStarRatings(calculator.handle, buffer)
	}), nil
}

// CalculateCatchModGroupStarRatings calculates catch mod group star ratings (NM/EZ/HR and NM/DT/HT groups).
func (d Difficulty) CalculateCatchModGroupStarRatings(beatmap *Beatmap) ([]float64, error) {
	if err := beatmap.checkOpen(); err != nil {
		return nil, err
	}

	ruleset, err := createNativeRuleset(RulesetCatch)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	var calculator C.PpppNativeCatchDifficultyCalculator
	if err := errorFromStatus(C.Pppp_CatchDifficultyCalculator_Create(ruleset, beatmap.handle(), &calculator)); err != nil {
		return nil, err
	}
	defer C.Pppp_CatchDifficultyCalculator_Destroy(calculator.handle)

	runtime.KeepAlive(beatmap)
	return readFixedDoublesUnchecked(9, func(buffer *C.double) C.PpppErrorCode {
		return C.Pppp_CatchDifficultyCalculator_CalculateModGroupStarRatings(calculator.handle, buffer)
	}), nil
}

func (d Difficulty) rulesetFor(beatmap *Beatmap) RulesetID {
	if d.Ruleset != nil {
		return *d.Ruleset
	}

	return beatmap.Mode()
}

func (d Difficulty) applyClockRate(set func(C.double) C.PpppErrorCode) error {
	if d.ClockRate == nil {
		return nil
	}
	return errorFromStatus(set(C.double(*d.ClockRate)))
}
