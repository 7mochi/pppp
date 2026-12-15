package pppp

/*
#include <stdlib.h>
#include "pppp/capi.h"
*/
import "C"

import (
	"runtime"
	"unsafe"
)

// RulesetID is a game mode, matching a beatmap's Mode.
type RulesetID int32

const (
	// RulesetOsu is osu!standard.
	RulesetOsu RulesetID = iota
	// RulesetTaiko is osu!taiko.
	RulesetTaiko
	// RulesetCatch is osu!catch.
	RulesetCatch
	// RulesetMania is osu!mania.
	RulesetMania
)

// Ruleset is a native ruleset handle.
type Ruleset struct {
	handle *C.PpppRuleset
	closed bool
}

// NewRulesetFromID creates a ruleset from its id.
func NewRulesetFromID(id RulesetID) (*Ruleset, error) {
	handle, err := createNativeRuleset(id)
	if err != nil {
		return nil, err
	}

	ruleset := &Ruleset{handle: handle}
	runtime.SetFinalizer(ruleset, (*Ruleset).Close)

	return ruleset, nil
}

// NewRulesetFromShortName creates a ruleset from "osu", "taiko", "fruits" or
// "mania".
func NewRulesetFromShortName(name string) (*Ruleset, error) {
	cname := C.CString(name)
	defer C.free(unsafe.Pointer(cname))

	var native C.PpppNativeRuleset
	if err := errorFromStatus(C.Pppp_Ruleset_CreateFromShortName(cname, &native)); err != nil {
		return nil, err
	}

	ruleset := &Ruleset{handle: native.handle}
	runtime.SetFinalizer(ruleset, (*Ruleset).Close)

	return ruleset, nil
}

// ShortName returns the ruleset's short name.
func (r *Ruleset) ShortName() (string, error) {
	if err := r.checkOpen(); err != nil {
		return "", err
	}

	return readStringUnchecked(func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode {
		return C.Pppp_Ruleset_GetShortName(r.handle, buffer, size)
	}), nil
}

// Close releases the ruleset.
func (r *Ruleset) Close() {
	if r == nil || r.closed {
		return
	}

	C.Pppp_Ruleset_Destroy(r.handle)
	r.closed = true
	runtime.SetFinalizer(r, nil)
}

func (r *Ruleset) checkOpen() error {
	if r == nil {
		return ErrClosed
	}
	if r.closed || r.handle == nil {
		return ErrClosed
	}
	return nil
}

func createNativeRuleset(id RulesetID) (*C.PpppRuleset, error) {
	var native C.PpppNativeRuleset
	if err := errorFromStatus(C.Pppp_Ruleset_CreateFromId(C.PpppInt32(id), &native)); err != nil {
		return nil, err
	}

	return native.handle, nil
}
