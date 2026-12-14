package pppp

// HitResult is a score judgement.
type HitResult int32

const (
	HitResultNone                HitResult = 0
	HitResultMiss                HitResult = 1
	HitResultMeh                 HitResult = 2
	HitResultOk                  HitResult = 3
	HitResultGood                HitResult = 4
	HitResultGreat               HitResult = 5
	HitResultPerfect             HitResult = 6
	HitResultSmallTickMiss       HitResult = 7
	HitResultSmallTickHit        HitResult = 8
	HitResultLargeTickMiss       HitResult = 9
	HitResultLargeTickHit        HitResult = 10
	HitResultSmallBonus          HitResult = 11
	HitResultLargeBonus          HitResult = 12
	HitResultIgnoreMiss          HitResult = 13
	HitResultIgnoreHit           HitResult = 14
	HitResultComboBreak          HitResult = 15
	HitResultSliderTailHit       HitResult = 16
	HitResultLegacyComboIncrease HitResult = 17
)
