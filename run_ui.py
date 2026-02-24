#!/usr/bin/env python3
"""
Launcher script for SimpleJuno Python UI.
Run from the project root directory.
"""

import sys
import os

# Add python directory to path
sys.path.insert(0, os.path.join(os.path.dirname(__file__), 'python'))

from simplejuno.__main__ import main

if __name__ == '__main__':
    sys.exit(main())
