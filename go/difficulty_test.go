package pppp

import "testing"

func TestDifficultyValues(t *testing.T) {
	tests := []struct {
		mapPath string
		stars   float64
		combo   int32
	}{
		{"shared/2785319.osu", 6.004027372552197, 909},
		{"shared/1028484.osu", 2.9144215641617333, 289},
		{"shared/2118524.osu", 3.2340182503279706, 730},
		{"shared/1638954.osu", 3.358304846842773, 956},
	}

	for _, test := range tests {
		t.Run(test.mapPath, func(t *testing.T) {
			beatmap := loadBeatmap(t, test.mapPath)
			attributes, err := (Difficulty{}).Calculate(beatmap)
			if err != nil {
				t.Fatal(err)
			}
			if attributes.Ruleset() != beatmap.Mode() {
				t.Errorf("Ruleset = %v", attributes.Ruleset())
			}

			base := baseOf(t, attributes)
			requireApprox(t, "StarRating", base.StarRating, test.stars)
			if base.MaxCombo != test.combo {
				t.Errorf("MaxCombo = %d, want %d", base.MaxCombo, test.combo)
			}
		})
	}
}

func TestDifficultySummary(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")

	summary, err := (Difficulty{}).CalculateSummary(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	attributes, err := (Difficulty{}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}

	base := baseOf(t, attributes)
	requireApprox(t, "StarRating", summary.StarRating, base.StarRating)
	if summary.MaxCombo != base.MaxCombo {
		t.Errorf("MaxCombo = %d, want %d", summary.MaxCombo, base.MaxCombo)
	}
}

func TestDifficultyMods(t *testing.T) {
	tests := []struct {
		name    string
		mapPath string
		mods    func(*testing.T) *Mods
		stars   float64
	}{
		{
			"specification",
			"shared/2118524.osu",
			func(t *testing.T) *Mods { return mustParseMods(t, "HR") },
			4.308291009137178,
		},
		{
			"legacy bits",
			"shared/2118524.osu",
			func(t *testing.T) *Mods { return mustLegacyMods(t, 16) },
			4.308291009137178,
		},
	}

	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			beatmap := loadBeatmap(t, test.mapPath)
			attributes, err := (Difficulty{Mods: test.mods(t)}).Calculate(beatmap)
			if err != nil {
				t.Fatal(err)
			}
			requireApprox(t, "StarRating", baseOf(t, attributes).StarRating, test.stars)
		})
	}
}

func TestDifficultyRuleset(t *testing.T) {
	ruleset := RulesetTaiko
	beatmap := loadBeatmap(t, "shared/2785319.osu")

	attributes, err := (Difficulty{Ruleset: &ruleset}).Calculate(beatmap)
	if err != nil {
		t.Fatal(err)
	}
	if attributes.Ruleset() != RulesetTaiko {
		t.Errorf("Ruleset = %v", attributes.Ruleset())
	}
	requireApprox(t, "StarRating", baseOf(t, attributes).StarRating, 4.752572620626138)
}

func TestDifficultyClockRate(t *testing.T) {
	beatmap := loadBeatmap(t, "osu/diffcalc-test.osu")

	t.Run("default", func(t *testing.T) {
		attributes, err := (Difficulty{Mods: mustParseMods(t, "DT")}).Calculate(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "StarRating", baseOf(t, attributes).StarRating, 9.467769487798352)
	})

	t.Run("custom", func(t *testing.T) {
		rate := 2.0
		attributes, err := (Difficulty{Mods: mustParseMods(t, "DT"), ClockRate: &rate}).Calculate(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "StarRating", baseOf(t, attributes).StarRating, 12.120899066435245)
	})
}

func TestDifficultyClassic(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")

	t.Run("with mods", func(t *testing.T) {
		mods := mustParseMods(t, "HD")
		implicit, err := (Difficulty{Mods: mods, Classic: true}).Calculate(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		explicit, err := (Difficulty{Mods: mustParseMods(t, "HD,CL")}).Calculate(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "StarRating", baseOf(t, implicit).StarRating, baseOf(t, explicit).StarRating)

		present, err := mods.Contains("CL")
		if err != nil {
			t.Fatal(err)
		}
		if present {
			t.Error("Classic mutated the caller's mods")
		}
	})

	t.Run("classic only", func(t *testing.T) {
		implicit, err := (Difficulty{Classic: true}).Calculate(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		explicit, err := (Difficulty{Mods: mustParseMods(t, "CL")}).Calculate(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "StarRating", baseOf(t, implicit).StarRating, baseOf(t, explicit).StarRating)
	})
}

func TestDifficultyTimed(t *testing.T) {
	t.Run("entries", func(t *testing.T) {
		timed, err := (Difficulty{}).CalculateTimed(loadBeatmap(t, "osu/diffcalc-test.osu"))
		if err != nil {
			t.Fatal(err)
		}
		if len(timed) != 124 {
			t.Fatalf("len = %d", len(timed))
		}

		if timed[62].Time != 18000 {
			t.Errorf("time = %v", timed[62].Time)
		}
		requireApprox(t, "StarRating", baseOf(t, timed[62].Attributes).StarRating, 5.727266936277771)
		if baseOf(t, timed[62].Attributes).MaxCombo != 63 {
			t.Errorf("MaxCombo = %d", baseOf(t, timed[62].Attributes).MaxCombo)
		}

		last := timed[len(timed)-1]
		if last.Time != 103000 {
			t.Errorf("time = %v", last.Time)
		}
		if baseOf(t, last.Attributes).MaxCombo != 239 {
			t.Errorf("MaxCombo = %d", baseOf(t, last.Attributes).MaxCombo)
		}
	})

	t.Run("empty", func(t *testing.T) {
		beatmap, err := NewBeatmapFromText("osu file format v14\n[General]\nMode: 0\n", ClientLazer)
		if err != nil {
			t.Fatal(err)
		}
		defer beatmap.Close()

		timed, err := (Difficulty{}).CalculateTimed(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		if len(timed) != 0 {
			t.Errorf("len = %d", len(timed))
		}
	})
}

func TestDifficultyStrains(t *testing.T) {
	t.Run("osu", func(t *testing.T) {
		strains, err := (Difficulty{Mods: mustParseMods(t, "HD,FL")}).CalculateStrains(loadBeatmap(t, "osu/diffcalc-test.osu"))
		if err != nil {
			t.Fatal(err)
		}

		osu, ok := strains.(*OsuStrains)
		if !ok {
			t.Fatalf("strains type = %T", strains)
		}
		if len(osu.Aim) != 143 {
			t.Fatalf("len(Aim) = %d", len(osu.Aim))
		}
		if len(osu.Flashlight) != 254 {
			t.Fatalf("len(Flashlight) = %d", len(osu.Flashlight))
		}
		requireApprox(t, "Aim[0].Value", osu.Aim[0].Value, 565.9124611595682)
		requireApprox(t, "Aim[0].SectionLength", osu.Aim[0].SectionLength, 400)
		requireApprox(t, "Flashlight[18].Value", osu.Flashlight[18].Value, 42.27047667030382)
	})

	t.Run("rulesets", func(t *testing.T) {
		tests := []struct {
			mapPath string
			ruleset RulesetID
			count   func(Strains) int
		}{
			{
				"taiko/diffcalc-test.osu",
				RulesetTaiko,
				func(strains Strains) int { return len(strains.(*TaikoStrains).SingleColourStamina) },
			},
			{
				"fruits/diffcalc-test.osu",
				RulesetCatch,
				func(strains Strains) int { return len(strains.(*CatchStrains).Movement) },
			},
			{
				"shared/mania-diffcalc-test.osu",
				RulesetMania,
				func(strains Strains) int { return len(strains.(*ManiaStrains).Strain) },
			},
		}

		for _, test := range tests {
			t.Run(test.mapPath, func(t *testing.T) {
				ruleset := test.ruleset
				strains, err := (Difficulty{Ruleset: &ruleset}).CalculateStrains(loadBeatmap(t, test.mapPath))
				if err != nil {
					t.Fatal(err)
				}
				if strains.Ruleset() != test.ruleset {
					t.Errorf("Ruleset = %v", strains.Ruleset())
				}
				if test.count(strains) == 0 {
					t.Error("strain series is empty")
				}
			})
		}
	})

	t.Run("empty", func(t *testing.T) {
		beatmap, err := NewBeatmapFromText("osu file format v14\n[General]\nMode: 0\n", ClientLazer)
		if err != nil {
			t.Fatal(err)
		}
		defer beatmap.Close()

		strains, err := (Difficulty{}).CalculateStrains(beatmap)
		if err != nil {
			t.Fatal(err)
		}
		osu, ok := strains.(*OsuStrains)
		if !ok {
			t.Fatalf("strains type = %T", strains)
		}
		if len(osu.Aim) != 0 || len(osu.Speed) != 0 {
			t.Errorf("aim/speed = %d/%d", len(osu.Aim), len(osu.Speed))
		}
	})
}

func TestOsuVisibilityStarRatings(t *testing.T) {
	stars, err := (Difficulty{}).CalculateOsuVisibilityStarRatings(loadBeatmap(t, "shared/2785319.osu"), 0)
	if err != nil {
		t.Fatal(err)
	}
	requireApproxSlice(t, "StarRating", stars, []float64{
		6.004027372552197,
		6.308336834596954,
		7.036258413665859,
		7.47402836368438,
	})
}

func TestOsuRateVisibilityStarRatings(t *testing.T) {
	stars, err := (Difficulty{}).CalculateOsuRateVisibilityStarRatings(loadBeatmap(t, "shared/2785319.osu"), 0)
	if err != nil {
		t.Fatal(err)
	}
	if len(stars) != 12 {
		t.Fatalf("len = %d", len(stars))
	}
	requireApprox(t, "stars[0]", stars[0], 6.004027372552197)
	requireApprox(t, "stars[4]", stars[4], 8.762958976840826)
	requireApprox(t, "stars[8]", stars[8], 4.698100146276796)
}

func TestManiaRateStarRatings(t *testing.T) {
	stars, err := (Difficulty{}).CalculateManiaRateStarRatings(loadBeatmap(t, "shared/1638954.osu"), 0)
	if err != nil {
		t.Fatal(err)
	}
	requireApproxSlice(t, "StarRating", stars, []float64{
		3.358304846842773,
		4.6072892053157295,
		2.704055491145084,
	})
}

func TestTaikoModGroupStarRatings(t *testing.T) {
	stars, err := (Difficulty{}).CalculateTaikoModGroupStarRatings(loadBeatmap(t, "shared/1028484.osu"))
	if err != nil {
		t.Fatal(err)
	}
	if len(stars) != 9 {
		t.Fatalf("len = %d", len(stars))
	}
	requireApproxSlice(t, "StarRating", stars[:3], []float64{
		2.9144215641617333,
		4.051329399964723,
		2.3460829873688636,
	})
}

func TestCatchModGroupStarRatings(t *testing.T) {
	stars, err := (Difficulty{}).CalculateCatchModGroupStarRatings(loadBeatmap(t, "shared/2118524.osu"))
	if err != nil {
		t.Fatal(err)
	}
	if len(stars) != 9 {
		t.Fatalf("len = %d", len(stars))
	}
	requireApproxSlice(t, "StarRating", stars[:3], []float64{
		3.2340182503279706,
		4.6192881825873275,
		2.5302148320272413,
	})
}
