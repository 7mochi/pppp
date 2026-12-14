package pppp

/*
#include "pppp/capi.h"
*/
import "C"

// Version returns the pp++ version.
func Version() string {
	return C.GoString(C.Pppp_Version())
}

// VersionNumber returns the pp++ version number.
func VersionNumber() uint32 {
	return uint32(C.Pppp_VersionNumber())
}

// ParserBackend returns the parser backend.
func ParserBackend() string {
	return C.GoString(C.Pppp_ParserBackend())
}

// MathBackend returns the math backend.
func MathBackend() string {
	return C.GoString(C.Pppp_MathBackend())
}
