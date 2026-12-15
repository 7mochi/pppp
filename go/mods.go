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

// Mods is a list of mods with their per-mod settings.
//
// Classic is set on Difficulty or Performance.
type Mods struct {
	handle  *C.PpppMods
	spec    *string
	bits    *uint32
	ruleset RulesetID
	closed  bool
}

// NewMods creates an empty mod set.
func NewMods() (*Mods, error) {
	var native C.PpppNativeMods
	if err := errorFromStatus(C.Pppp_Mods_Create(&native)); err != nil {
		return nil, err
	}

	mods := &Mods{handle: native.handle}
	runtime.SetFinalizer(mods, (*Mods).Close)

	return mods, nil
}

// NewModsFromSpec creates a mod set from a specification.
func NewModsFromSpec(specification string) (*Mods, error) {
	mods, err := NewMods()
	if err != nil {
		return nil, err
	}

	if err := mods.Parse(specification); err != nil {
		mods.Close()
		return nil, err
	}

	return mods, nil
}

// NewModsFromLegacy creates a mod set from osu!stable's bitmask.
func NewModsFromLegacy(bits uint32, ruleset RulesetID) (*Mods, error) {
	mods, err := NewMods()
	if err != nil {
		return nil, err
	}

	if err := mods.SetLegacy(bits, ruleset); err != nil {
		mods.Close()
		return nil, err
	}

	return mods, nil
}

// Parse replaces the mod set with the parsed specification.
func (m *Mods) Parse(specification string) error {
	if err := m.checkOpen(); err != nil {
		return err
	}

	cspecification := C.CString(specification)
	defer C.free(unsafe.Pointer(cspecification))

	if err := errorFromStatus(C.Pppp_Mods_Parse(m.handle, cspecification)); err != nil {
		return err
	}

	m.spec = &specification
	m.bits = nil

	return nil
}

// SetLegacy replaces the mod set with osu!stable's bitmask.
func (m *Mods) SetLegacy(bits uint32, ruleset RulesetID) error {
	if err := m.checkOpen(); err != nil {
		return err
	}

	status := C.Pppp_Mods_FromLegacy(m.handle, C.PpppUint32(bits), C.PpppInt32(ruleset))
	if err := errorFromStatus(status); err != nil {
		return err
	}

	m.bits = &bits
	m.ruleset = ruleset
	m.spec = nil

	return nil
}

// Contains reports whether the mod set contains an acronym.
func (m *Mods) Contains(acronym string) (bool, error) {
	if err := m.checkOpen(); err != nil {
		return false, err
	}

	cacronym := C.CString(acronym)
	defer C.free(unsafe.Pointer(cacronym))

	var present C.PpppBool
	if err := errorFromStatus(C.Pppp_Mods_Contains(m.handle, cacronym, &present)); err != nil {
		return false, err
	}

	return present != 0, nil
}

// Len returns the number of mods in the set.
func (m *Mods) Len() (int, error) {
	if err := m.checkOpen(); err != nil {
		return 0, err
	}

	var count C.PpppInt32
	_ = C.Pppp_Mods_GetCount(m.handle, &count)
	return int(count), nil
}

// Acronym returns the acronym of the mod at index.
func (m *Mods) Acronym(index int) (string, error) {
	if err := m.checkOpen(); err != nil {
		return "", err
	}

	return readString(func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode {
		return C.Pppp_Mods_GetAcronym(m.handle, C.PpppInt32(index), buffer, size)
	})
}

// ClockRate returns the mod set's clock rate.
func (m *Mods) ClockRate() (float64, error) {
	if err := m.checkOpen(); err != nil {
		return 0, err
	}

	var rate C.double
	_ = C.Pppp_Mods_GetClockRate(m.handle, &rate)
	return float64(rate), nil
}

// LegacyBits returns the mod set as osu!stable's bitmask.
func (m *Mods) LegacyBits(ruleset RulesetID) (uint32, error) {
	if err := m.checkOpen(); err != nil {
		return 0, err
	}

	var bits C.PpppUint32
	status := C.Pppp_Mods_GetLegacyBits(m.handle, C.PpppInt32(ruleset), &bits)
	if err := errorFromStatus(status); err != nil {
		return 0, err
	}
	return uint32(bits), nil
}

// Close releases the mod set.
func (m *Mods) Close() {
	if m == nil || m.closed {
		return
	}

	C.Pppp_Mods_Destroy(m.handle)
	m.closed = true
	runtime.SetFinalizer(m, nil)
}

func (m *Mods) addClassic() error {
	if err := m.checkOpen(); err != nil {
		return err
	}

	return errorFromStatus(C.Pppp_Mods_AddClassic(m.handle))
}

func (m *Mods) withClassic() (*Mods, error) {
	clone, err := NewMods()
	if err != nil {
		return nil, err
	}

	if m != nil {
		if err := m.checkOpen(); err != nil {
			clone.Close()
			return nil, err
		}

		switch {
		case m.spec != nil:
			if err := clone.Parse(*m.spec); err != nil {
				clone.Close()
				return nil, err
			}
		case m.bits != nil:
			if err := clone.SetLegacy(*m.bits, m.ruleset); err != nil {
				clone.Close()
				return nil, err
			}
		}
	}

	if err := clone.addClassic(); err != nil {
		clone.Close()
		return nil, err
	}

	return clone, nil
}

// prepareMods returns the native mods for a calculation.
func prepareMods(mods *Mods, classic bool) (*C.PpppMods, func(), error) {
	if !classic {
		if mods == nil {
			return nil, func() {}, nil
		}

		if err := mods.checkOpen(); err != nil {
			return nil, nil, err
		}

		return mods.handle, func() {}, nil
	}

	clone, err := mods.withClassic()
	if err != nil {
		return nil, nil, err
	}

	return clone.handle, clone.Close, nil
}

func (m *Mods) checkOpen() error {
	if m == nil {
		return ErrClosed
	}
	if m.closed || m.handle == nil {
		return ErrClosed
	}
	return nil
}
