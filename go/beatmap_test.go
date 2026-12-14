package pppp

import (
	"errors"
	"testing"
)

func TestBeatmapMetadata(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")

	title, err := beatmap.Title()
	if err != nil {
		t.Fatal(err)
	}
	if title != "re[in]flaw" {
		t.Errorf("Title = %q", title)
	}

	artist, err := beatmap.Artist()
	if err != nil {
		t.Fatal(err)
	}
	if artist != "MYUKKE." {
		t.Errorf("Artist = %q", artist)
	}

	version, err := beatmap.Version()
	if err != nil {
		t.Fatal(err)
	}
	if version != "toybot's Expert" {
		t.Errorf("Version = %q", version)
	}

	if beatmap.ID() != 2785319 {
		t.Errorf("ID = %d", beatmap.ID())
	}
	if beatmap.FormatVersion() != 14 {
		t.Errorf("FormatVersion = %d", beatmap.FormatVersion())
	}
	if beatmap.Mode() != RulesetOsu {
		t.Errorf("Mode = %v", beatmap.Mode())
	}
	if beatmap.StackLeniency() <= 0 {
		t.Errorf("StackLeniency = %v", beatmap.StackLeniency())
	}

	difficulty := beatmap.Difficulty()
	if difficulty.ApproachRate <= 0 {
		t.Errorf("ApproachRate = %v", difficulty.ApproachRate)
	}

	keys, err := beatmap.DefaultManiaKeyCount()
	if err != nil {
		t.Fatal(err)
	}
	if keys != 7 {
		t.Errorf("DefaultManiaKeyCount = %d", keys)
	}
}

func TestNewBeatmapFromTextAndBytes(t *testing.T) {
	const text = "osu file format v14\n[General]\nMode:0\n"

	tests := []struct {
		name    string
		newFunc func(string, Client) (*Beatmap, error)
	}{
		{"text", NewBeatmapFromText},
		{"bytes", func(text string, client Client) (*Beatmap, error) {
			return NewBeatmapFromBytes([]byte(text), client)
		}},
	}

	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			beatmap, err := test.newFunc(text, ClientLazer)
			if err != nil {
				t.Fatal(err)
			}
			defer beatmap.Close()

			title, err := beatmap.Title()
			if err != nil {
				t.Fatal(err)
			}
			if title != "" {
				t.Errorf("Title = %q", title)
			}
			if beatmap.Mode() != RulesetOsu {
				t.Errorf("Mode = %v", beatmap.Mode())
			}
		})
	}
}

func TestBeatmapParseError(t *testing.T) {
	_, err := NewBeatmapFromFile("/no/such/map.osu", ClientLazer)
	requireErrorCode(t, err, CodeParse)
}

func TestBeatmapClosed(t *testing.T) {
	beatmap := loadBeatmap(t, "shared/2785319.osu")
	beatmap.Close()

	if !beatmap.Closed() {
		t.Fatal("Closed is false after Close")
	}
	if _, err := beatmap.Title(); !errors.Is(err, ErrClosed) {
		t.Errorf("Title error = %v", err)
	}
	if _, err := (Difficulty{}).Calculate(beatmap); !errors.Is(err, ErrClosed) {
		t.Errorf("Calculate error = %v", err)
	}
}
