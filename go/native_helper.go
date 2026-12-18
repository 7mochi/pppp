package pppp

/*
#cgo CFLAGS: -I${SRCDIR}/native/include
#cgo linux,amd64 LDFLAGS: -L${SRCDIR}/native/linux-x64 -Wl,-rpath,${SRCDIR}/native/linux-x64 -lpppp_c
#cgo linux,arm64 LDFLAGS: -L${SRCDIR}/native/linux-arm64 -Wl,-rpath,${SRCDIR}/native/linux-arm64 -lpppp_c
#cgo linux,arm LDFLAGS: -L${SRCDIR}/native/linux-arm -Wl,-rpath,${SRCDIR}/native/linux-arm -lpppp_c
#cgo darwin,amd64 LDFLAGS: -L${SRCDIR}/native/osx-x64 -Wl,-rpath,${SRCDIR}/native/osx-x64 -lpppp_c
#cgo darwin,arm64 LDFLAGS: -L${SRCDIR}/native/osx-arm64 -Wl,-rpath,${SRCDIR}/native/osx-arm64 -lpppp_c
#cgo windows,amd64 LDFLAGS: -L${SRCDIR}/native/win-x64 -lpppp_c
#cgo windows,386 LDFLAGS: -L${SRCDIR}/native/win-x86 -lpppp_c
#cgo windows,arm64 LDFLAGS: -L${SRCDIR}/native/win-arm64 -lpppp_c
#include "pppp/capi.h"
*/
import "C"

import "unsafe"

func errorFromStatus(status C.PpppErrorCode) error {
	code := ErrorCode(status)
	if code == CodeSuccess {
		return nil
	}

	e := &Error{Code: code}
	if message := C.Pppp_ErrorHandler_GetLastMessage(); message != nil {
		e.Message = C.GoString(message)
	}

	return e
}

func readStringBuffer(query func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode) ([]C.char, error) {
	var size C.PpppInt32
	status := query(nil, &size)
	if ErrorCode(status) != CodeBufferSizeQuery {
		return nil, errorFromStatus(status)
	}

	if size <= 0 {
		return []C.char{}, nil
	}

	buffer := make([]C.char, int(size))
	status = query(&buffer[0], &size)
	if err := errorFromStatus(status); err != nil {
		return nil, err
	}

	return buffer, nil
}

func readString(query func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode) (string, error) {
	buffer, err := readStringBuffer(query)
	if err != nil {
		return "", err
	}

	if len(buffer) == 0 {
		return "", nil
	}

	return C.GoString(&buffer[0]), nil
}

func readStringUnchecked(query func(buffer *C.char, size *C.PpppInt32) C.PpppErrorCode) string {
	var size C.PpppInt32
	_ = query(nil, &size)
	if size <= 0 {
		return ""
	}

	buffer := make([]C.char, int(size))
	_ = query(&buffer[0], &size)

	return C.GoString(&buffer[0])
}

func readStrainPeaksUnchecked(query func(buffer *C.PpppStrainPeak,
	size *C.PpppInt32) C.PpppErrorCode) []StrainPeak {
	var size C.PpppInt32
	_ = query(nil, &size)
	if size <= 0 {
		return []StrainPeak{}
	}

	buffer := make([]C.PpppStrainPeak, int(size))
	_ = query(&buffer[0], &size)

	peaks := make([]StrainPeak, len(buffer))
	for i, peak := range buffer {
		peaks[i] = StrainPeak{
			Value:         float64(peak.value),
			SectionLength: float64(peak.section_length),
		}
	}

	return peaks
}

func readFixedDoublesUnchecked(count int, query func(buffer *C.double) C.PpppErrorCode) []float64 {
	values := make([]float64, count)
	_ = query((*C.double)(unsafe.Pointer(&values[0])))

	return values
}
