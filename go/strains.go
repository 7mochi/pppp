package pppp

// Strains is a beatmap's strain series.
type Strains interface {
	// Ruleset returns the ruleset these strains belong to.
	Ruleset() RulesetID
}

// StrainPeak is a strain peak produced by a skill.
type StrainPeak struct {
	// Value is the strain value of this peak.
	Value float64
	// SectionLength is the length of the strain section in ms.
	SectionLength float64
}

// OsuStrains is the result of calculating the strains on an osu! map.
type OsuStrains struct {
	// Aim contains strain peaks of the aim skill.
	Aim []StrainPeak
	// AimNoSliders contains strain peaks of the aim skill without sliders.
	AimNoSliders []StrainPeak
	// Speed contains strain peaks of the speed skill.
	Speed []StrainPeak
	// Reading contains strain peaks of the reading skill.
	Reading []StrainPeak
	// Flashlight contains strain peaks of the flashlight skill.
	Flashlight []StrainPeak
}

// Ruleset returns RulesetOsu.
func (*OsuStrains) Ruleset() RulesetID { return RulesetOsu }

// TaikoStrains is the result of calculating the strains on an osu!taiko map.
type TaikoStrains struct {
	// Colour contains strain peaks of the color skill.
	Colour []StrainPeak
	// Reading contains strain peaks of the reading skill.
	Reading []StrainPeak
	// Rhythm contains strain peaks of the rhythm skill.
	Rhythm []StrainPeak
	// Stamina contains strain peaks of the stamina skill.
	Stamina []StrainPeak
	// SingleColourStamina contains strain peaks of the single color stamina skill.
	SingleColourStamina []StrainPeak
}

// Ruleset returns RulesetTaiko.
func (*TaikoStrains) Ruleset() RulesetID { return RulesetTaiko }

// CatchStrains is the result of calculating the strains on an osu!catch map.
type CatchStrains struct {
	// Movement contains strain peaks of the movement skill.
	Movement []StrainPeak
}

// Ruleset returns RulesetCatch.
func (*CatchStrains) Ruleset() RulesetID { return RulesetCatch }

// ManiaStrains is the result of calculating the strains on an osu!mania map.
type ManiaStrains struct {
	// Strain contains strain peaks of the strain skill.
	Strain []StrainPeak
}

// Ruleset returns RulesetMania.
func (*ManiaStrains) Ruleset() RulesetID { return RulesetMania }
