package pppp

import (
	"errors"
	"fmt"
)

// ErrorCode is a pp++ status code.
type ErrorCode int32

const (
	CodeBufferSizeQuery    ErrorCode = -1
	CodeSuccess            ErrorCode = 0
	CodeInvalidArgument    ErrorCode = 1
	CodeRulesetUnavailable ErrorCode = 2
	CodeUnexpectedRuleset  ErrorCode = 3
	CodeParse              ErrorCode = 4
	CodeAllocation         ErrorCode = 5
	CodeSliderPath         ErrorCode = 6
	CodeInternal           ErrorCode = 7
	CodeFailure            ErrorCode = 127
)

// Error is a pp++ error.
type Error struct {
	Code    ErrorCode
	Message string
}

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
