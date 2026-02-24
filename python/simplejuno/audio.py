"""
Python bindings for the PipeWire audio and MIDI backends.
"""

import ctypes
from ctypes import c_void_p, c_float
import threading
import os


# Locate the shared library
def _find_library():
    """Find the libsimplejuno shared library."""
    search_paths = [
        '/home/pfrields/Projects/simplejuno/build/src/libsimplejuno.so',
        '/home/pfrields/Projects/simplejuno/build/src/libsimplejuno.so.0',
        '/home/pfrields/Projects/simplejuno/build/src/libsimplejuno.so.0.1.0',
        '/usr/local/lib64/libsimplejuno.so',
        '/usr/lib64/libsimplejuno.so',
        '/usr/local/lib/libsimplejuno.so',
        '/usr/lib/libsimplejuno.so',
    ]

    for path in search_paths:
        if os.path.exists(path):
            return path

    return 'libsimplejuno.so'


_lib = ctypes.CDLL(_find_library())

# PipeWire audio backend functions (defined in pipewire.c)
_lib.pipewire_backend_new.argtypes = [c_void_p, c_float]
_lib.pipewire_backend_new.restype = c_void_p

_lib.pipewire_backend_free.argtypes = [c_void_p]
_lib.pipewire_backend_free.restype = None

_lib.pipewire_backend_get_loop.argtypes = [c_void_p]
_lib.pipewire_backend_get_loop.restype = c_void_p

# PipeWire MIDI backend functions (defined in pipewire_midi.c)
_lib.pipewire_midi_backend_new.argtypes = [c_void_p, c_void_p]
_lib.pipewire_midi_backend_new.restype = c_void_p

_lib.pipewire_midi_backend_free.argtypes = [c_void_p]
_lib.pipewire_midi_backend_free.restype = None

# PipeWire loop functions (from PipeWire library)
try:
    _pw = ctypes.CDLL('libpipewire-0.3.so')
    _pw.pw_main_loop_get_loop.argtypes = [c_void_p]
    _pw.pw_main_loop_get_loop.restype = c_void_p
    _pw.pw_loop_iterate.argtypes = [c_void_p, ctypes.c_int]
    _pw.pw_loop_iterate.restype = ctypes.c_int
except OSError:
    _pw = None


class AudioBackend:
    """Manages PipeWire audio output and MIDI input."""

    def __init__(self, engine, sample_rate=48000.0):
        """
        Create a new audio backend.

        Args:
            engine: Engine instance (from engine.py)
            sample_rate: Sample rate in Hz
        """
        self._engine = engine
        self._sample_rate = sample_rate
        self._audio_backend = None
        self._midi_backend = None
        self._main_loop = None
        self._loop = None
        self._running = False
        self._thread = None

        # Create audio backend
        self._audio_backend = _lib.pipewire_backend_new(
            engine.handle,
            c_float(sample_rate)
        )

        if not self._audio_backend:
            raise RuntimeError("Failed to create PipeWire audio backend")

        # Get the PipeWire loop
        self._main_loop = _lib.pipewire_backend_get_loop(self._audio_backend)
        if not self._main_loop:
            raise RuntimeError("Failed to get PipeWire main loop")

        if _pw:
            self._loop = _pw.pw_main_loop_get_loop(self._main_loop)
        else:
            raise RuntimeError("PipeWire library not available")

        # Create MIDI backend
        self._midi_backend = _lib.pipewire_midi_backend_new(
            self._loop,
            engine.handle
        )

        if not self._midi_backend:
            print("Warning: Failed to create MIDI backend (MIDI input disabled)")

    def __del__(self):
        """Clean up when the object is destroyed."""
        self.stop()

        if self._midi_backend:
            _lib.pipewire_midi_backend_free(self._midi_backend)
            self._midi_backend = None

        if self._audio_backend:
            _lib.pipewire_backend_free(self._audio_backend)
            self._audio_backend = None

    def start(self):
        """Start the audio processing thread."""
        if self._running:
            return

        self._running = True
        self._thread = threading.Thread(target=self._run_loop, daemon=True)
        self._thread.start()

    def stop(self):
        """Stop the audio processing thread."""
        if not self._running:
            return

        self._running = False
        if self._thread:
            self._thread.join(timeout=2.0)
            self._thread = None

    def _run_loop(self):
        """Run the PipeWire event loop (runs in separate thread)."""
        while self._running and _pw:
            # Iterate the loop with 10ms timeout
            _pw.pw_loop_iterate(self._loop, 10000)

    @property
    def is_running(self):
        """Check if the audio backend is running."""
        return self._running
