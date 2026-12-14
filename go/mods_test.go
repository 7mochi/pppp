package pppp

import "testing"

func TestNewModsFromSpec(t *testing.T) {
	mods := mustParseMods(t, "HD,DT:speed_change=1.4")

	t.Run("len", func(t *testing.T) {
		count, err := mods.Len()
		if err != nil {
			t.Fatal(err)
		}
		if count != 2 {
			t.Errorf("Len = %d", count)
		}
	})

	t.Run("contains", func(t *testing.T) {
		tests := []struct {
			acronym string
			want    bool
		}{
			{"HD", true},
			{"HR", false},
		}

		for _, test := range tests {
			t.Run(test.acronym, func(t *testing.T) {
				present, err := mods.Contains(test.acronym)
				if err != nil {
					t.Fatal(err)
				}
				if present != test.want {
					t.Errorf("Contains(%q) = %v, want %v", test.acronym, present, test.want)
				}
			})
		}
	})

	t.Run("clock rate", func(t *testing.T) {
		rate, err := mods.ClockRate()
		if err != nil {
			t.Fatal(err)
		}
		requireApprox(t, "ClockRate", rate, 1.4)
	})

	t.Run("acronym", func(t *testing.T) {
		acronym, err := mods.Acronym(0)
		if err != nil {
			t.Fatal(err)
		}
		if acronym != "HD" {
			t.Errorf("Acronym(0) = %q", acronym)
		}
	})

	t.Run("legacy bits", func(t *testing.T) {
		bits, err := mods.LegacyBits(RulesetOsu)
		if err != nil {
			t.Fatal(err)
		}
		if bits != 72 {
			t.Errorf("LegacyBits = %d", bits)
		}
	})
}

func TestNewModsFromLegacy(t *testing.T) {
	mods := mustLegacyMods(t, 16)

	present, err := mods.Contains("HR")
	if err != nil {
		t.Fatal(err)
	}
	if !present {
		t.Error("Contains(HR) = false")
	}
}

func TestModsSetLegacy(t *testing.T) {
	mods := mustParseMods(t, "HD")
	if err := mods.SetLegacy(0x48, RulesetOsu); err != nil {
		t.Fatal(err)
	}

	for _, acronym := range []string{"HD", "DT"} {
		present, err := mods.Contains(acronym)
		if err != nil {
			t.Fatal(err)
		}
		if !present {
			t.Errorf("Contains(%q) = false", acronym)
		}
	}
}

func TestModsErrors(t *testing.T) {
	mods := mustParseMods(t, "HD")

	tests := []struct {
		name string
		run  func() error
		want ErrorCode
	}{
		{"parse", func() error { return mods.Parse("bad") }, CodeInvalidArgument},
		{"acronym index", func() error {
			_, err := mods.Acronym(99)
			return err
		}, CodeInvalidArgument},
		{"legacy ruleset", func() error {
			_, err := mods.LegacyBits(RulesetID(4))
			return err
		}, CodeRulesetUnavailable},
	}

	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			requireErrorCode(t, test.run(), test.want)
		})
	}
}
