"""Version and parser backend of the loaded library."""

from __future__ import annotations

from pppp._ctypes import _native

__version__ = _native.Pppp_Version().decode("utf-8")
"""The pp++ version."""

parser_backend = _native.Pppp_ParserBackend().decode("utf-8")
"""The instruction-set implementation used by the parser."""

math_backend = _native.Pppp_MathBackend().decode("utf-8")
"""The instruction-set implementation used by difficulty math."""
