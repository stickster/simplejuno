#!/usr/bin/env python3
"""
Entry point for running SimpleJuno as a Python module.
Usage: python -m simplejuno
"""

import sys
import gi

gi.require_version('Gtk', '4.0')
gi.require_version('Adw', '1')

from simplejuno.application import SimpleJunoApplication


def main():
    """Main entry point."""
    app = SimpleJunoApplication()
    return app.run(sys.argv)


if __name__ == '__main__':
    sys.exit(main())
