package pppp

import "testing"

func TestVersion(t *testing.T) {
	if Version() == "" {
		t.Fatal("Version is empty")
	}
	if VersionNumber() == 0 {
		t.Fatal("VersionNumber is zero")
	}

	backends := []struct {
		name  string
		value string
	}{
		{"parser", ParserBackend()},
		{"math", MathBackend()},
	}

	for _, backend := range backends {
		t.Run(backend.name, func(t *testing.T) {
			switch backend.value {
			case "scalar", "sse2", "ssse3", "avx", "avx2", "avx512", "neon":
			default:
				t.Errorf("unexpected backend %q", backend.value)
			}
		})
	}
}
