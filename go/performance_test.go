package pppp

import (
	"errors"
	"testing"
)

func TestOsuPerformance(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	osu := attributes.(*OsuDifficultyAttributes)

	performance := Performance{
		MaxCombo: 909,
		Accuracy: 1.0,
		Statistics: map[HitResult]int32{
			HitResultGreat:         601,
			HitResultSliderTailHit: osu.SliderCount,
		},
	}

	t.Run("without attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, nil)
		if err != nil {
			t.Fatal(err)
		}
		osuResult, ok := result.(*OsuPerformanceAttributes)
		if !ok {
			t.Fatalf("performance type = %T", result)
		}

		requireApprox(t, "Total", osuResult.Total, 311.12291439817415)
		requireApprox(t, "Aim", osuResult.Aim, 145.6445052900323)
		requireApprox(t, "Speed", osuResult.Speed, 58.95733900093419)
		requireApprox(t, "Accuracy", osuResult.Accuracy, 98.99847982709288)
		requireApprox(t, "Reading", osuResult.Reading, 2.360766192291899)
		if osuResult.ScoreBasedEstimatedMissCount != nil {
			t.Errorf("ScoreBasedEstimatedMissCount = %v", *osuResult.ScoreBasedEstimatedMissCount)
		}
	})

	t.Run("with attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, attributes)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*OsuPerformanceAttributes).Total, 311.12291439817415)
	})
}

func TestTaikoPerformance(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/1028484.osu")
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}

	performance := Performance{
		MaxCombo:   289,
		Accuracy:   1.0,
		Statistics: map[HitResult]int32{HitResultGreat: 289},
	}

	t.Run("without attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, nil)
		if err != nil {
			t.Fatal(err)
		}
		taiko, ok := result.(*TaikoPerformanceAttributes)
		if !ok {
			t.Fatalf("performance type = %T", result)
		}

		requireApprox(t, "Total", taiko.Total, 130.430003700088)
		requireApprox(t, "Difficulty", taiko.Difficulty, 33.64611490191814)
		requireApprox(t, "Accuracy", taiko.Accuracy, 96.78388879816987)
		if taiko.EstimatedUnstableRate == nil {
			t.Fatal("EstimatedUnstableRate is nil")
		}
		requireApprox(t, "EstimatedUnstableRate", *taiko.EstimatedUnstableRate, 146.3238357972284)
	})

	t.Run("with attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, attributes)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*TaikoPerformanceAttributes).Total, 130.430003700088)
	})
}

func TestCatchPerformance(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2118524.osu")
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	catch := attributes.(*CatchDifficultyAttributes)

	performance := Performance{
		MaxCombo: catch.MaxCombo,
		Accuracy: 1.0,
		Statistics: map[HitResult]int32{
			HitResultGreat:        728,
			HitResultLargeTickHit: 2,
			HitResultSmallTickHit: 263,
		},
	}

	t.Run("without attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, nil)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*CatchPerformanceAttributes).Total, 123.60828857439874)
	})

	t.Run("with attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, attributes)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*CatchPerformanceAttributes).Total, 123.60828857439874)
	})
}

func TestManiaPerformance(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/1638954.osu")
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	mania := attributes.(*ManiaDifficultyAttributes)

	performance := Performance{
		MaxCombo:   mania.MaxCombo,
		Accuracy:   1.0,
		Statistics: map[HitResult]int32{HitResultPerfect: 715},
	}

	t.Run("without attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, nil)
		if err != nil {
			t.Fatal(err)
		}
		maniaResult, ok := result.(*ManiaPerformanceAttributes)
		if !ok {
			t.Fatalf("performance type = %T", result)
		}

		requireApprox(t, "Total", maniaResult.Total, 109.15923333856236)
		requireApprox(t, "Difficulty", maniaResult.Difficulty, 109.15923333856236)
	})

	t.Run("with attributes", func(t *testing.T) {
		result, err := performance.Calculate(beatmap, attributes)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*ManiaPerformanceAttributes).Total, 109.15923333856236)
	})
}

func TestPerformanceClassic(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	osu := attributes.(*OsuDifficultyAttributes)

	statistics := map[HitResult]int32{
		HitResultGreat:         601,
		HitResultSliderTailHit: osu.SliderCount,
	}

	t.Run("mods", func(t *testing.T) {
		result, err := (Performance{
			Mods:       mustParseMods(t, "CL"),
			MaxCombo:   909,
			Accuracy:   1.0,
			Statistics: statistics,
		}).Calculate(beatmap, nil)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*OsuPerformanceAttributes).Total, 293.03278626136455)
	})

	t.Run("classic option", func(t *testing.T) {
		result, err := (Performance{
			Classic:    true,
			MaxCombo:   909,
			Accuracy:   1.0,
			Statistics: statistics,
		}).Calculate(beatmap, nil)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "Total", result.(*OsuPerformanceAttributes).Total, 293.03278626136455)
	})
}

func TestPerformanceMissesOverride(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")

	base, err := (Performance{
		MaxCombo: 909,
		Accuracy: 1.0,
		Misses:   int32Pointer(0),
	}).Calculate(beatmap, nil)
	if err != nil {
		t.Fatal(err)
	}

	override, err := (Performance{
		MaxCombo: 909,
		Accuracy: 1.0,
		Misses:   int32Pointer(0),
		Statistics: map[HitResult]int32{
			HitResultMiss: 4,
		},
	}).Calculate(beatmap, nil)
	if err != nil {
		t.Fatal(err)
	}

	requireApprox(t, "Total", override.(*OsuPerformanceAttributes).Total, base.(*OsuPerformanceAttributes).Total)
}

func TestPerformanceLegacyTotalScore(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	osu := attributes.(*OsuDifficultyAttributes)

	result, err := (Performance{
		Mods:             mustParseMods(t, "CL"),
		MaxCombo:         909,
		Accuracy:         1.0,
		LegacyTotalScore: int64Pointer(600000),
		Statistics: map[HitResult]int32{
			HitResultGreat:         601,
			HitResultSliderTailHit: osu.SliderCount,
		},
	}).Calculate(beatmap, nil)
	if err != nil {
		t.Fatal(err)
	}
	if result.(*OsuPerformanceAttributes).ScoreBasedEstimatedMissCount == nil {
		t.Error("ScoreBasedEstimatedMissCount is nil")
	}
}

func TestPerformanceUnsupportedHitResult(t *testing.T) {
	_, err := (Performance{
		Statistics: map[HitResult]int32{HitResultNone: 1},
	}).Calculate(loadBeatmap(t, "shared/2785319.osu"), nil)
	if err == nil {
		t.Fatal("expected an error")
	}
}

func TestPerformanceTypedNilAttributes(t *testing.T) {
	var attributes *OsuDifficultyAttributes

	_, err := (Performance{}).Calculate(loadBeatmap(t, "shared/2785319.osu"), attributes)
	requireErrorCode(t, err, CodeUnexpectedRuleset)
}

func TestPerformanceClosedMods(t *testing.T) {
	mods := mustParseMods(t, "HD")
	mods.Close()

	_, err := (Performance{Mods: mods}).Calculate(loadBeatmap(t, "shared/2785319.osu"), nil)
	if !errors.Is(err, ErrClosed) {
		t.Errorf("error = %v", err)
	}
}
