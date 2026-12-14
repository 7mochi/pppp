package pppp

import (
	"errors"
	"math"
	"path/filepath"
	"testing"
)

const resourceDir = "../tests/resources"

func loadBeatmap(t *testing.T, name string) *Beatmap {
	t.Helper()

	beatmap, err := NewBeatmapFromFile(filepath.Join(resourceDir, name), ClientLazer)
	if err != nil {
		t.Fatalf("NewBeatmapFromFile(%q): %v", name, err)
	}
	t.Cleanup(beatmap.Close)
	return beatmap
}

func mustParseMods(t *testing.T, specification string) *Mods {
	t.Helper()

	mods, err := NewModsFromSpec(specification)
	if err != nil {
		t.Fatalf("NewModsFromSpec(%q): %v", specification, err)
	}
	t.Cleanup(mods.Close)
	return mods
}

func mustLegacyMods(t *testing.T, bits uint32) *Mods {
	t.Helper()

	mods, err := NewModsFromLegacy(bits, RulesetOsu)
	if err != nil {
		t.Fatalf("NewModsFromLegacy(%d): %v", bits, err)
	}
	t.Cleanup(mods.Close)
	return mods
}

func requireApprox(t *testing.T, name string, got, want float64) {
	t.Helper()

	tolerance := 1e-6 * math.Max(1, math.Abs(want))
	if math.Abs(got-want) > tolerance {
		t.Errorf("%s = %v, want %v", name, got, want)
	}
}

func requireApproxSlice(t *testing.T, name string, got, want []float64) {
	t.Helper()

	if len(got) != len(want) {
		t.Fatalf("%s length = %d, want %d", name, len(got), len(want))
	}
	for i := range want {
		requireApprox(t, name, got[i], want[i])
	}
}

func requireErrorCode(t *testing.T, err error, want ErrorCode) {
	t.Helper()

	var native *Error
	if !errors.As(err, &native) {
		t.Fatalf("error %v is not a *pppp.Error", err)
	}
	if native.Code != want {
		t.Fatalf("error code = %v, want %v", native.Code, want)
	}
}

func baseOf(t *testing.T, attributes DifficultyAttributes) BaseDifficultyAttributes {
	t.Helper()

	switch typed := attributes.(type) {
	case *OsuDifficultyAttributes:
		return typed.BaseDifficultyAttributes
	case *TaikoDifficultyAttributes:
		return typed.BaseDifficultyAttributes
	case *CatchDifficultyAttributes:
		return typed.BaseDifficultyAttributes
	case *ManiaDifficultyAttributes:
		return typed.BaseDifficultyAttributes
	default:
		t.Fatalf("unexpected difficulty attributes %T", attributes)
		return BaseDifficultyAttributes{}
	}
}

func int32Pointer(value int32) *int32 {
	return &value
}

func int64Pointer(value int64) *int64 {
	return &value
}
