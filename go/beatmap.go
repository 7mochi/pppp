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

// Client selects the beatmap parser rules.
// Parsing rules can differ between osu!stable and osu!lazer for the same map.
// This does not depend on the map's format version: a v128 map parsed as
// ClientStable uses stable's v14 rules.
type Client int32

const (
	// ClientStable uses osu!stable's parsing rules.
	ClientStable Client = iota
	// ClientLazer uses osu!lazer's parsing rules.
	ClientLazer
)

// BeatmapDifficulty is a parsed beatmap's difficulty settings.
type BeatmapDifficulty struct {
	// DrainRate is the drain rate of the associated beatmap.
	DrainRate float64
	// CircleSize is the circle size of the associated beatmap.
	CircleSize float64
	// OverallDifficulty is the overall difficulty of the associated beatmap.
	OverallDifficulty float64
	// ApproachRate is the approach rate of the associated beatmap.
	ApproachRate float64
	// SliderMultiplier is the base slider velocity of the associated beatmap.
	// This was known as "SliderMultiplier" in the .osu format and stable editor.
	SliderMultiplier float64
	// SliderTickRate is the slider tick rate of the associated beatmap.
	SliderTickRate float64
}

// Beatmap is a parsed beatmap.
type Beatmap struct {
	native C.PpppNativeBeatmap
	closed bool
}

func newBeatmap(native C.PpppNativeBeatmap) *Beatmap {
	beatmap := &Beatmap{native: native}
	runtime.SetFinalizer(beatmap, (*Beatmap).Close)

	return beatmap
}

// NewBeatmapFromFile parses a beatmap from a .osu file.
func NewBeatmapFromFile(path string, client Client) (*Beatmap, error) {
	cpath := C.CString(path)
	defer C.free(unsafe.Pointer(cpath))

	var native C.PpppNativeBeatmap
	if err := errorFromStatus(C.Pppp_Beatmap_CreateFromFile(cpath, C.PpppClient(client), &native)); err != nil {
		return nil, err
	}

	return newBeatmap(native), nil
}

// NewBeatmapFromText parses a beatmap from the text of a .osu file.
func NewBeatmapFromText(text string, client Client) (*Beatmap, error) {
	ctext := C.CString(text)
	defer C.free(unsafe.Pointer(ctext))

	var native C.PpppNativeBeatmap
	if err := errorFromStatus(C.Pppp_Beatmap_CreateFromText(ctext, C.PpppClient(client), &native)); err != nil {
		return nil, err
	}

	return newBeatmap(native), nil
}

// NewBeatmapFromBytes parses a beatmap from the bytes of a .osu file.
func NewBeatmapFromBytes(data []byte, client Client) (*Beatmap, error) {
	var dummy byte
	pointer := unsafe.Pointer(&dummy)
	if len(data) > 0 {
		pointer = unsafe.Pointer(&data[0])
	}

	var native C.PpppNativeBeatmap
	status := C.Pppp_Beatmap_CreateFromBytes(pointer, C.size_t(len(data)), C.PpppClient(client), &native)
	if err := errorFromStatus(status); err != nil {
		return nil, err
	}

	return newBeatmap(native), nil
}

// Title returns the beatmap title.
func (b *Beatmap) Title() (string, error) {
	if err := b.checkOpen(); err != nil {
		return "", err
	}

	return readStringUnchecked(func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode {
		return C.Pppp_Beatmap_GetTitle(b.native.handle, buffer, size)
	}), nil
}

// Artist returns the beatmap artist.
func (b *Beatmap) Artist() (string, error) {
	if err := b.checkOpen(); err != nil {
		return "", err
	}

	return readStringUnchecked(func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode {
		return C.Pppp_Beatmap_GetArtist(b.native.handle, buffer, size)
	}), nil
}

// Version returns the beatmap difficulty name.
func (b *Beatmap) Version() (string, error) {
	if err := b.checkOpen(); err != nil {
		return "", err
	}

	return readStringUnchecked(func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode {
		return C.Pppp_Beatmap_GetVersion(b.native.handle, buffer, size)
	}), nil
}

// ID returns the beatmap's online id.
func (b *Beatmap) ID() int64 {
	return int64(b.native.beatmap_id)
}

// FormatVersion returns the .osu file format version.
func (b *Beatmap) FormatVersion() int32 {
	return int32(b.native.format_version)
}

// Mode returns the beatmap's ruleset id.
func (b *Beatmap) Mode() RulesetID {
	return RulesetID(b.native.ruleset_id)
}

// StackLeniency returns the beatmap's stack leniency.
func (b *Beatmap) StackLeniency() float64 {
	return float64(b.native.stack_leniency)
}

// Difficulty returns the beatmap's difficulty settings.
func (b *Beatmap) Difficulty() BeatmapDifficulty {
	return BeatmapDifficulty{
		DrainRate:         float64(b.native.drain_rate),
		CircleSize:        float64(b.native.circle_size),
		OverallDifficulty: float64(b.native.overall_difficulty),
		ApproachRate:      float64(b.native.approach_rate),
		SliderMultiplier:  float64(b.native.slider_multiplier),
		SliderTickRate:    float64(b.native.slider_tick_rate),
	}
}

// DefaultManiaKeyCount returns the default key count when converting a standard
// beatmap to mania.
func (b *Beatmap) DefaultManiaKeyCount() (int32, error) {
	if err := b.checkOpen(); err != nil {
		return 0, err
	}

	var columns C.PpppInt32
	_ = C.Pppp_Beatmap_GetDefaultManiaKeyCount(b.native.handle, &columns)

	return int32(columns), nil
}

// Closed reports whether Close has been called.
func (b *Beatmap) Closed() bool {
	return b == nil || b.closed
}

// Close releases the beatmap.
func (b *Beatmap) Close() {
	if b == nil || b.closed {
		return
	}

	C.Pppp_Beatmap_Destroy(b.native.handle)
	b.closed = true
	runtime.SetFinalizer(b, nil)
}

func (b *Beatmap) handle() *C.PpppBeatmap {
	return b.native.handle
}

func (b *Beatmap) checkOpen() error {
	if b == nil || b.closed || b.native.handle == nil {
		return ErrClosed
	}

	return nil
}

func checkInputs(beatmap *Beatmap, mods *Mods) error {
	if err := beatmap.checkOpen(); err != nil {
		return err
	}

	if mods != nil {
		return mods.checkOpen()
	}

	return nil
}
