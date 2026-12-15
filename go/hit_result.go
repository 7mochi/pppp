package pppp

// HitResult is a score judgement.
type HitResult int32

const (
	// HitResultNone indicates that the object has not been judged yet.
	HitResultNone HitResult = 0
	// HitResultMiss indicates that the object has been judged as a miss.
	// This miss window should determine how early a hit can be before it is considered for judgement
	// (as opposed to being ignored as "too far in the future"). It should also define when a forced
	// miss should be triggered (as a result of no user input in time).
	HitResultMiss  HitResult = 1
	HitResultMeh   HitResult = 2
	HitResultOk    HitResult = 3
	HitResultGood  HitResult = 4
	HitResultGreat HitResult = 5
	// HitResultPerfect is an optional timing window tighter than HitResultGreat. By default it gives
	// no bonus accuracy or score; to have it affect scoring, consider adding a nested bonus object.
	HitResultPerfect HitResult = 6
	// HitResultSmallTickMiss indicates small tick miss.
	HitResultSmallTickMiss HitResult = 7
	// HitResultSmallTickHit indicates a small tick hit.
	HitResultSmallTickHit HitResult = 8
	// HitResultLargeTickMiss indicates a large tick miss.
	HitResultLargeTickMiss HitResult = 9
	// HitResultLargeTickHit indicates a large tick hit.
	HitResultLargeTickHit HitResult = 10
	// HitResultSmallBonus indicates a small bonus.
	HitResultSmallBonus HitResult = 11
	// HitResultLargeBonus indicates a large bonus.
	HitResultLargeBonus HitResult = 12
	// HitResultIgnoreMiss indicates a miss that should be ignored for scoring purposes.
	HitResultIgnoreMiss HitResult = 13
	// HitResultIgnoreHit indicates a hit that should be ignored for scoring purposes.
	HitResultIgnoreHit HitResult = 14
	// HitResultComboBreak indicates that a combo break should occur, but does not otherwise affect
	// score. May be paired with HitResultIgnoreHit.
	HitResultComboBreak HitResult = 15
	// HitResultSliderTailHit is a special tick judgement to increase the valuation of the final tick
	// of a slider. The default minimum result is HitResultIgnoreMiss, but may be overridden to
	// HitResultLargeTickMiss.
	HitResultSliderTailHit HitResult = 16
	// HitResultLegacyComboIncrease is a special result used as a padding value for legacy rulesets.
	// It is a hit type and affects combo, but does not affect the base score, so it does not affect
	// accuracy. DO NOT USE FOR ANYTHING EVER. This is used when dealing with legacy scores, which
	// historically only have counts stored for 300/100/50/miss. For these scores, we pad the hit
	// statistics with HitResultLegacyComboIncrease to meet the correct max combo for the score.
	HitResultLegacyComboIncrease HitResult = 17
)
