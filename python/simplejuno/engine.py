"""
Python bindings to the SimpleJuno C audio engine using ctypes.
"""

import ctypes
import os
from ctypes import c_void_p, c_float, c_uint8, c_uint32, c_int, CFUNCTYPE
from enum import IntEnum


# Locate the shared library
def _find_library():
    """Find the libsimplejuno shared library."""
    # Try common locations
    search_paths = [
        # Build directory (for development)
        '/home/pfrields/Projects/simplejuno/build/src/libsimplejuno.so',
        '/home/pfrields/Projects/simplejuno/build/src/libsimplejuno.so.0',
        '/home/pfrields/Projects/simplejuno/build/src/libsimplejuno.so.0.1.0',
        # System installation
        '/usr/local/lib64/libsimplejuno.so',
        '/usr/lib64/libsimplejuno.so',
        '/usr/local/lib/libsimplejuno.so',
        '/usr/lib/libsimplejuno.so',
    ]

    for path in search_paths:
        if os.path.exists(path):
            return path

    # Fall back to system library search
    return 'libsimplejuno.so'


# Load the library
_lib_path = _find_library()
_lib = ctypes.CDLL(_lib_path)


# Parameter IDs (must match params.h)
class Param(IntEnum):
    """Synthesizer parameter IDs."""
    # LFO
    LFO_RATE = 0
    LFO_DELAY = 1    # Changed from LFO_WAVEFORM to match C code

    # DCO
    DCO_LFO = 2
    DCO_PWM = 3
    DCO_PWM_MODE = 4
    DCO_NOISE = 5    # Swapped with DCO_SUB
    DCO_SUB = 6      # Swapped with DCO_NOISE

    # VCF (Filter)
    HPF_CUTOFF = 7   # Changed from HPF_FREQ to match C code
    VCF_FREQ = 8
    VCF_RES = 9
    VCF_ENV = 10
    VCF_LFO = 11
    VCF_KYBD = 12

    # Envelope (BEFORE VCA_LEVEL in C!)
    ENV_A = 13       # Moved before VCA_LEVEL
    ENV_D = 14
    ENV_S = 15
    ENV_R = 16

    # VCA (Amplifier)
    VCA_LEVEL = 17   # Moved after envelope

    # Chorus
    CHORUS_I = 18
    CHORUS_II = 19


# Define C function signatures
_lib.sj_engine_new.argtypes = [c_float]
_lib.sj_engine_new.restype = c_void_p

_lib.sj_engine_free.argtypes = [c_void_p]
_lib.sj_engine_free.restype = None

_lib.sj_engine_set_param.argtypes = [c_void_p, c_int, c_float]
_lib.sj_engine_set_param.restype = None

_lib.sj_engine_get_param.argtypes = [c_void_p, c_int]
_lib.sj_engine_get_param.restype = c_float

_lib.sj_engine_note_on.argtypes = [c_void_p, c_uint8, c_uint8]
_lib.sj_engine_note_on.restype = None

_lib.sj_engine_note_off.argtypes = [c_void_p, c_uint8]
_lib.sj_engine_note_off.restype = None

_lib.sj_engine_get_active_voices.argtypes = [c_void_p]
_lib.sj_engine_get_active_voices.restype = c_int

_lib.sj_engine_reset.argtypes = [c_void_p]
_lib.sj_engine_reset.restype = None

# Voice state callback type
# Signature: void callback(void* userdata, int active_count, const bool* voice_states)
VoiceStateCallbackType = CFUNCTYPE(None, c_void_p, c_int, ctypes.POINTER(ctypes.c_bool))

_lib.sj_engine_set_voice_callback.argtypes = [c_void_p, VoiceStateCallbackType, c_void_p]
_lib.sj_engine_set_voice_callback.restype = None


class Engine:
    """Python wrapper for the SimpleJuno synthesis engine."""

    def __init__(self, sample_rate=48000.0):
        """
        Create a new synthesis engine.

        Args:
            sample_rate: Sample rate in Hz (default: 48000.0)
        """
        self._engine = _lib.sj_engine_new(c_float(sample_rate))
        if not self._engine:
            raise RuntimeError("Failed to create synthesis engine")

        self.sample_rate = sample_rate
        self._voice_callback = None  # Keep reference to prevent GC
        self._voice_callback_python = None  # Python callback

    def __del__(self):
        """Clean up the engine when the object is destroyed."""
        if hasattr(self, '_engine') and self._engine:
            _lib.sj_engine_free(self._engine)
            self._engine = None

    def set_param(self, param_id, value):
        """
        Set a parameter value.

        Args:
            param_id: Parameter ID (use Param enum)
            value: Normalized value (0.0 to 1.0)
        """
        if not 0.0 <= value <= 1.0:
            raise ValueError(f"Parameter value must be between 0.0 and 1.0, got {value}")

        _lib.sj_engine_set_param(self._engine, c_int(param_id), c_float(value))

    def get_param(self, param_id):
        """
        Get a parameter value.

        Args:
            param_id: Parameter ID (use Param enum)

        Returns:
            Normalized parameter value (0.0 to 1.0)
        """
        return _lib.sj_engine_get_param(self._engine, c_int(param_id))

    def note_on(self, note, velocity=100):
        """
        Trigger a note on.

        Args:
            note: MIDI note number (0-127)
            velocity: MIDI velocity (0-127, default: 100)
        """
        if not 0 <= note <= 127:
            raise ValueError(f"Note must be between 0 and 127, got {note}")
        if not 0 <= velocity <= 127:
            raise ValueError(f"Velocity must be between 0 and 127, got {velocity}")

        _lib.sj_engine_note_on(self._engine, c_uint8(note), c_uint8(velocity))

    def note_off(self, note):
        """
        Trigger a note off.

        Args:
            note: MIDI note number (0-127)
        """
        if not 0 <= note <= 127:
            raise ValueError(f"Note must be between 0 and 127, got {note}")

        _lib.sj_engine_note_off(self._engine, c_uint8(note))

    def get_active_voices(self):
        """
        Get the number of currently active voices.

        Returns:
            Number of active voices (0-6 for JUNO-60)
        """
        return _lib.sj_engine_get_active_voices(self._engine)

    def reset(self):
        """Reset the engine state (all notes off, reset LFO phase, etc.)."""
        _lib.sj_engine_reset(self._engine)

    @property
    def handle(self):
        """Get the raw C pointer to the engine (for PipeWire backend)."""
        return self._engine

    def set_voice_callback(self, callback):
        """
        Set a callback to be called when voice count changes.

        Args:
            callback: Function taking two arguments (active_voice_count: int, voice_states: list[bool])
                     or None to disable callback
        """
        if callback is None:
            self._voice_callback = None
            self._voice_callback_python = None
            _lib.sj_engine_set_voice_callback(self._engine, None, None)
        else:
            # Wrap the Python callback to match C signature
            def c_callback(userdata, count, voice_states_ptr):
                # Convert C bool array to Python list
                voice_states = [voice_states_ptr[i] for i in range(6)]
                callback(count, voice_states)

            # Create C function pointer and keep reference
            self._voice_callback = VoiceStateCallbackType(c_callback)
            self._voice_callback_python = callback
            _lib.sj_engine_set_voice_callback(self._engine, self._voice_callback, None)
