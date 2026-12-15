package pppp

/*
#include "pppp/capi.h"
*/
import "C"

import (
	"fmt"
	"runtime"
)

// Performance is the settings for a performance calculation.
type Performance struct {
	// Mods specifies mods.
	Mods *Mods
	// MaxCombo is the maximum combo achieved by the score.
	MaxCombo int32
	// Accuracy is the score's accuracy.
	Accuracy float64
	// Misses is the number of misses. Overrides the miss count in Statistics.
	Misses *int32
	// Statistics contains the hit result counts.
	Statistics map[HitResult]int32
	// LegacyTotalScore is used to preserve the total score for legacy scores.
	// Not populated when the score is not a legacy score.
	LegacyTotalScore *int64
	// Classic adds the classic mod.
	Classic bool
}

// Calculate calculates a score's performance. A nil attributes value calculates
// difficulty internally.
func (p Performance) Calculate(beatmap *Beatmap, attributes DifficultyAttributes) (PerformanceAttributes, error) {
	if err := checkInputs(beatmap, p.Mods); err != nil {
		return nil, err
	}

	id, err := performanceRuleset(beatmap, attributes)
	if err != nil {
		return nil, err
	}

	ruleset, err := createNativeRuleset(id)
	if err != nil {
		return nil, err
	}
	defer C.Pppp_Ruleset_Destroy(ruleset)

	mods, closeMods, err := prepareMods(p.Mods, p.Classic)
	if err != nil {
		return nil, err
	}
	defer closeMods()

	score := C.PpppNativeScoreInfo{
		ruleset:   ruleset,
		beatmap:   beatmap.handle(),
		mods:      mods,
		max_combo: C.PpppInt32(p.MaxCombo),
		accuracy:  C.double(p.Accuracy),
	}

	if p.LegacyTotalScore != nil {
		score.legacy_total_score.has_value = 1
		score.legacy_total_score.value = C.PpppInt64(*p.LegacyTotalScore)
	}

	for result, count := range p.Statistics {
		if !setStatistic(&score, result, count) {
			return nil, fmt.Errorf("pppp: unsupported hit result %d", result)
		}
	}

	if p.Misses != nil {
		score.count_miss = C.PpppInt32(*p.Misses)
	}

	switch id {
	case RulesetOsu:
		var difficulty *C.PpppOsuDifficultyAttributes
		if attributes != nil {
			typed, ok := attributes.(*OsuDifficultyAttributes)
			if !ok {
				return nil, &Error{Code: CodeUnexpectedRuleset}
			}

			native := osuDifficultyToNative(typed)
			difficulty = &native
		}

		var calculator C.PpppNativeOsuPerformanceCalculator
		if err := errorFromStatus(C.Pppp_OsuPerformanceCalculator_Create(&calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_OsuPerformanceCalculator_Destroy(calculator.handle)

		var native C.PpppOsuPerformanceAttributes
		if err := errorFromStatus(C.Pppp_OsuPerformanceCalculator_Calculate(calculator.handle, &score, difficulty, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(p.Mods)

		return osuPerformanceFromNative(native), nil

	case RulesetTaiko:
		var difficulty *C.PpppTaikoDifficultyAttributes
		if attributes != nil {
			typed, ok := attributes.(*TaikoDifficultyAttributes)
			if !ok {
				return nil, &Error{Code: CodeUnexpectedRuleset}
			}

			native := taikoDifficultyToNative(typed)
			difficulty = &native
		}

		var calculator C.PpppNativeTaikoPerformanceCalculator
		if err := errorFromStatus(C.Pppp_TaikoPerformanceCalculator_Create(&calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_TaikoPerformanceCalculator_Destroy(calculator.handle)

		var native C.PpppTaikoPerformanceAttributes
		if err := errorFromStatus(C.Pppp_TaikoPerformanceCalculator_Calculate(calculator.handle, &score, difficulty, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(p.Mods)

		return taikoPerformanceFromNative(native), nil

	case RulesetCatch:
		var difficulty *C.PpppCatchDifficultyAttributes
		if attributes != nil {
			typed, ok := attributes.(*CatchDifficultyAttributes)
			if !ok {
				return nil, &Error{Code: CodeUnexpectedRuleset}
			}

			native := catchDifficultyToNative(typed)
			difficulty = &native
		}

		var calculator C.PpppNativeCatchPerformanceCalculator
		if err := errorFromStatus(C.Pppp_CatchPerformanceCalculator_Create(&calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_CatchPerformanceCalculator_Destroy(calculator.handle)

		var native C.PpppCatchPerformanceAttributes
		if err := errorFromStatus(C.Pppp_CatchPerformanceCalculator_Calculate(calculator.handle, &score, difficulty, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(p.Mods)

		return catchPerformanceFromNative(native), nil

	case RulesetMania:
		var difficulty *C.PpppManiaDifficultyAttributes
		if attributes != nil {
			typed, ok := attributes.(*ManiaDifficultyAttributes)
			if !ok {
				return nil, &Error{Code: CodeUnexpectedRuleset}
			}

			native := maniaDifficultyToNative(typed)
			difficulty = &native
		}

		var calculator C.PpppNativeManiaPerformanceCalculator
		if err := errorFromStatus(C.Pppp_ManiaPerformanceCalculator_Create(&calculator)); err != nil {
			return nil, err
		}
		defer C.Pppp_ManiaPerformanceCalculator_Destroy(calculator.handle)

		var native C.PpppManiaPerformanceAttributes
		if err := errorFromStatus(C.Pppp_ManiaPerformanceCalculator_Calculate(calculator.handle, &score, difficulty, &native)); err != nil {
			return nil, err
		}

		runtime.KeepAlive(beatmap)
		runtime.KeepAlive(p.Mods)

		return maniaPerformanceFromNative(native), nil

	default:
		return nil, fmt.Errorf("pppp: unsupported ruleset %d", id)
	}
}

func performanceRuleset(beatmap *Beatmap, attributes DifficultyAttributes) (RulesetID, error) {
	if attributes == nil {
		return beatmap.Mode(), nil
	}

	id, ok := attributesRuleset(attributes)
	if !ok {
		return 0, &Error{Code: CodeUnexpectedRuleset}
	}

	return id, nil
}

func attributesRuleset(attributes DifficultyAttributes) (RulesetID, bool) {
	switch typed := attributes.(type) {
	case *OsuDifficultyAttributes:
		if typed != nil {
			return RulesetOsu, true
		}
	case *TaikoDifficultyAttributes:
		if typed != nil {
			return RulesetTaiko, true
		}
	case *CatchDifficultyAttributes:
		if typed != nil {
			return RulesetCatch, true
		}
	case *ManiaDifficultyAttributes:
		if typed != nil {
			return RulesetMania, true
		}
	}

	return 0, false
}

func setStatistic(score *C.PpppNativeScoreInfo, result HitResult, count int32) bool {
	switch result {
	case HitResultMiss:
		score.count_miss = C.PpppInt32(count)
	case HitResultMeh:
		score.count_meh = C.PpppInt32(count)
	case HitResultOk:
		score.count_ok = C.PpppInt32(count)
	case HitResultGood:
		score.count_good = C.PpppInt32(count)
	case HitResultGreat:
		score.count_great = C.PpppInt32(count)
	case HitResultPerfect:
		score.count_perfect = C.PpppInt32(count)
	case HitResultSmallTickMiss:
		score.count_small_tick_miss = C.PpppInt32(count)
	case HitResultSmallTickHit:
		score.count_small_tick_hit = C.PpppInt32(count)
	case HitResultLargeTickMiss:
		score.count_large_tick_miss = C.PpppInt32(count)
	case HitResultLargeTickHit:
		score.count_large_tick_hit = C.PpppInt32(count)
	case HitResultSliderTailHit:
		score.count_slider_tail_hit = C.PpppInt32(count)
	default:
		return false
	}

	return true
}
