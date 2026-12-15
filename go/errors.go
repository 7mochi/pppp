package pppp

import (
	"errors"
	"fmt"
)

// ErrorCode is a pp++ status code.
type ErrorCode int32

const (
	// CodeBufferSizeQuery queries the required buffer size.
	CodeBufferSizeQuery ErrorCode = -1
	// CodeSuccess indicates success.
	CodeSuccess ErrorCode = 0
	// CodeInvalidArgument indicates an invalid argument.
	CodeInvalidArgument ErrorCode = 1
	// CodeRulesetUnavailable indicates an unavailable ruleset.
	CodeRulesetUnavailable ErrorCode = 2
	// CodeUnexpectedRuleset indicates an unexpected ruleset.
	CodeUnexpectedRuleset ErrorCode = 3
	// CodeParse indicates a beatmap parse error.
	CodeParse ErrorCode = 4
	// CodeAllocation indicates an allocation error.
	CodeAllocation ErrorCode = 5
	// CodeSliderPath indicates a slider path error.
	CodeSliderPath ErrorCode = 6
	// CodeInternal indicates an internal error.
	CodeInternal ErrorCode = 7
	// CodeFailure indicates a generic failure.
	CodeFailure ErrorCode = 127
)

// Error is a pp++ error.
type Error struct {
	// Code is the pp++ status code.
	Code ErrorCode
	// Message is the error message.
	Message string
}

// Error returns the error message.
func (e *Error) Error() string {
	if e.Message != "" {
		return e.Message
	}
	return fmt.Sprintf("pppp: error code %d", int32(e.Code))
}

var (
	// ErrClosed is returned when a closed handle is used.
	ErrClosed = errors.New("pppp: object is closed")

	errNilBeatmap = errors.New("pppp: beatmap is nil")
)
