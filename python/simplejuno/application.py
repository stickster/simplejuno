"""
Main GTK4 application for SimpleJuno.
"""

import gi

gi.require_version('Gtk', '4.0')
gi.require_version('Adw', '1')

from gi.repository import Gtk, Adw, GLib

from simplejuno.engine import Engine
from simplejuno.audio import AudioBackend
from simplejuno.window import SimpleJunoWindow


class SimpleJunoApplication(Adw.Application):
    """Main application class for SimpleJuno."""

    def __init__(self):
        """Initialize the application."""
        super().__init__(
            application_id='com.github.simplejuno',
            flags=0
        )

        self.engine = None
        self.audio_backend = None
        self.window = None

    def do_activate(self):
        """Called when the application is activated."""
        # Create window if it doesn't exist
        if not self.window:
            # Create synthesis engine
            self.engine = Engine(sample_rate=48000.0)

            # Create audio backend
            self.audio_backend = AudioBackend(self.engine, sample_rate=48000.0)

            # Create main window
            self.window = SimpleJunoWindow(
                application=self,
                engine=self.engine,
                audio_backend=self.audio_backend
            )

        # Present the window
        self.window.present()

        # Start audio
        if self.audio_backend and not self.audio_backend.is_running:
            self.audio_backend.start()

    def do_shutdown(self):
        """Called when the application is shutting down."""
        # Stop audio
        if self.audio_backend:
            self.audio_backend.stop()

        # Call parent shutdown
        Adw.Application.do_shutdown(self)
