package pppp

// Strains is a beatmap's strain series.
type Strains interface {
	Ruleset() RulesetID
}

// StrainsBase has the common strain fields.
type StrainsBase struct {
	StartTime     float64
	SectionLength float64
}

// OsuStrains is the strain series for osu!standard maps.
type OsuStrains struct {
	StrainsBase
	Aim          []float64
	AimNoSliders []float64
	Speed        []float64
	Reading      []float64
	Flashlight   []float64
}

func (*OsuStrains) Ruleset() RulesetID { return RulesetOsu }

// TaikoStrains is the strain series for osu!taiko maps.
type TaikoStrains struct {
	StrainsBase
	Colour              []float64
	Reading             []float64
	Rhythm              []float64
	Stamina             []float64
	SingleColourStamina []float64
}

func (*TaikoStrains) Ruleset() RulesetID { return RulesetTaiko }

// CatchStrains is the strain series for osu!catch maps.
type CatchStrains struct {
	StrainsBase
	Movement []float64
}

func (*CatchStrains) Ruleset() RulesetID { return RulesetCatch }

// ManiaStrains is the strain series for osu!mania maps.
type ManiaStrains struct {
	StrainsBase
	Strain []float64
}

func (*ManiaStrains) Ruleset() RulesetID { return RulesetMania }
