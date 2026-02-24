#!/usr/bin/env python3
"""Test script to verify voice indicator callback works correctly."""

import sys
sys.path.insert(0, '/home/pfrields/Projects/simplejuno/python')

from simplejuno.engine import Engine

def callback_handler(count, voice_states):
    """Test callback handler."""
    print(f"Voice count changed: {count}")
    print(f"Voice states: {voice_states}")
    for i, active in enumerate(voice_states):
        indicator = "●" if active else "○"
        print(f"  Voice {i}: {indicator}")

# Create engine
print("Creating engine...")
engine = Engine(sample_rate=48000.0)

# Set callback
print("Setting callback...")
engine.set_voice_callback(callback_handler)

# Trigger some notes
print("\nTriggering note 60...")
engine.note_on(60, 100)

# Get active voices
active = engine.get_active_voices()
print(f"Active voices: {active}")

print("\nTriggering note 64...")
engine.note_on(64, 100)

print("\nReleasing note 60...")
engine.note_off(60)

print("\nReleasing note 64...")
engine.note_off(64)

print("\nTest complete!")
