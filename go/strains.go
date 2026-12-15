package pppp

// Strains is a beatmap's strain series.
type Strains interface {
	// Ruleset returns the ruleset these strains belong to.
	Ruleset() RulesetID
}

// StrainsBase has the common strain fields.
type StrainsBase struct {
	// StartTime is the start time of the strain series.
	StartTime float64
	// SectionLength is the time between two strains in ms.
	SectionLength float64
}

// OsuStrains is the result of calculating the strains on an osu! map.
// Suitable to plot the difficulty of a map over time.
type OsuStrains struct {
	StrainsBase
	// Aim contains strain peaks of the aim skill.
	Aim []float64
	// AimNoSliders contains strain peaks of the aim skill without sliders.
	AimNoSliders []float64
	// Speed contains strain peaks of the speed skill.
	Speed []float64
	// Reading contains strain peaks of the reading skill.
	Reading []float64
	// Flashlight contains strain peaks of the flashlight skill.
	Flashlight []float64
}

// Ruleset returns RulesetOsu.
func (*OsuStrains) Ruleset() RulesetID { return RulesetOsu }

// TaikoStrains is the result of calculating the strains on an osu!taiko map.
// Suitable to plot the difficulty of a map over time.
type TaikoStrains struct {
	StrainsBase
	// Colour contains strain peaks of the color skill.
	Colour []float64
	// Reading contains strain peaks of the reading skill.
	Reading []float64
	// Rhythm contains strain peaks of the rhythm skill.
	Rhythm []float64
	// Stamina contains strain peaks of the stamina skill.
	Stamina []float64
	// SingleColourStamina contains strain peaks of the single color stamina skill.
	SingleColourStamina []float64
}

// Ruleset returns RulesetTaiko.
func (*TaikoStrains) Ruleset() RulesetID { return RulesetTaiko }

// CatchStrains is the result of calculating the strains on an osu!catch map.
// Suitable to plot the difficulty of a map over time.
type CatchStrains struct {
	StrainsBase
	// Movement contains strain peaks of the movement skill.
	Movement []float64
}

// Ruleset returns RulesetCatch.
func (*CatchStrains) Ruleset() RulesetID { return RulesetCatch }

// ManiaStrains is the result of calculating the strains on an osu!mania map.
// Suitable to plot the difficulty of a map over time.
type ManiaStrains struct {
	StrainsBase
	// Strain contains strain peaks of the strain skill.
	Strain []float64
}

// Ruleset returns RulesetMania.
func (*ManiaStrains) Ruleset() RulesetID { return RulesetMania }
