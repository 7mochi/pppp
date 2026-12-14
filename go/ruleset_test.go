package pppp

import "testing"

func TestNewRulesetFromID(t *testing.T) {
	tests := []struct {
		name string
		id   RulesetID
		want string
	}{
		{"osu", RulesetOsu, "osu"},
		{"taiko", RulesetTaiko, "taiko"},
		{"catch", RulesetCatch, "fruits"},
		{"mania", RulesetMania, "mania"},
	}

	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			ruleset, err := NewRulesetFromID(test.id)
			if err != nil {
				t.Fatal(err)
			}
			defer ruleset.Close()

			name, err := ruleset.ShortName()
			if err != nil {
				t.Fatal(err)
			}
			if name != test.want {
				t.Errorf("ShortName = %q, want %q", name, test.want)
			}
		})
	}

	t.Run("invalid", func(t *testing.T) {
		_, err := NewRulesetFromID(4)
		requireErrorCode(t, err, CodeRulesetUnavailable)
	})
}

func TestNewRulesetFromShortName(t *testing.T) {
	tests := []struct {
		name string
		in   string
		want string
	}{
		{"osu", "osu", "osu"},
		{"taiko", "taiko", "taiko"},
		{"catch", "fruits", "fruits"},
		{"mania", "mania", "mania"},
	}

	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			ruleset, err := NewRulesetFromShortName(test.in)
			if err != nil {
				t.Fatal(err)
			}
			defer ruleset.Close()

			name, err := ruleset.ShortName()
			if err != nil {
				t.Fatal(err)
			}
			if name != test.want {
				t.Errorf("ShortName = %q, want %q", name, test.want)
			}
		})
	}

	t.Run("invalid", func(t *testing.T) {
		_, err := NewRulesetFromShortName("nope")
		requireErrorCode(t, err, CodeRulesetUnavailable)
	})
}
