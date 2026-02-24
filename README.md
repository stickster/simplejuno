# SimpleJuno - Virtual JUNO-60 Synthesizer

A native Linux GNOME application that emulates the Roland JUNO-60 vintage analog synthesizer. Built with Python GTK4/Libadwaita for the UI and a high-performance C audio engine.

![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue.svg)

## Features

### Synthesis Engine (C)
- **6-voice polyphony** with intelligent voice stealing
- **DCO (Digitally Controlled Oscillators)**
  - Sawtooth, pulse, and sub-oscillator waveforms
  - PolyBLEP antialiasing for clean sound
  - Pulse Width Modulation (manual and LFO-controlled)
  - White noise generator
- **VCF (Voltage Controlled Filter)**
  - 24dB/octave resonant low-pass filter
  - High-pass filter
  - Envelope modulation
  - LFO modulation
  - Keyboard tracking
- **VCA (Voltage Controlled Amplifier)**
  - ADSR envelope generator
  - Velocity sensitivity
- **LFO (Low Frequency Oscillator)**
  - Triangle and square waveforms
  - Modulates pitch and filter cutoff
- **Chorus Effect**
  - Bucket-brigade style (emulates MN3009/MN3101)
  - Two modes: Chorus I (0.4Hz) and Chorus II (0.6Hz)
  - Stackable for thicker sound
- **Audio Backend**: PipeWire integration for low-latency audio
- **MIDI Input**: Full MIDI keyboard support via PipeWire

### Python GTK4 UI
- Modern GNOME-style interface using Libadwaita
- Real-time parameter control
- Computer keyboard playability (ZXCVBNM keys)
- Voice count display
- All JUNO-60 parameters accessible

## Requirements

### Build Dependencies
- Meson >= 0.60
- Ninja
- GCC or Clang
- pkg-config

### Runtime Dependencies
- **C Libraries:**
  - GLib >= 2.74
  - GObject >= 2.74
  - PipeWire >= 0.3.50
  - libm (math library)

- **Python (for UI):**
  - Python >= 3.10
  - PyGObject >= 3.42
  - GTK4 >= 4.10
  - Libadwaita >= 1.3

## Building

### 1. Configure the build

```bash
cd /home/pfrields/Projects/simplejuno
meson setup build
```

### 2. Compile

```bash
ninja -C build
```

### 3. Optional: Install system-wide

```bash
sudo ninja -C build install
```

## Running

### Python GTK4 UI (Standalone Application)

```bash
./run_ui.py
```

Or if installed system-wide:

```bash
python3 -m simplejuno
```

### Test Programs

The project includes several test programs for the C audio engine:

```bash
# Simple synth test with default parameters
./build/src/test_simple

# Phase 2 feature test (LFO, PWM, chorus, etc.)
./build/src/test_phase2

# Full synthesis engine test
./build/src/test_synth

# Sine wave test (audio backend verification)
./build/src/test_sine

# MIDI input test
./build/src/test_midi
```

## Using the Synthesizer

### Computer Keyboard

Play notes using your computer keyboard:

| Key | Note |
|-----|------|
| Z | C4 |
| S | C#4 |
| X | D4 |
| D | D#4 |
| C | E4 |
| V | F4 |
| G | F#4 |
| B | G4 |
| H | G#4 |
| N | A4 |
| J | A#4 |
| M | B4 |
| , | C5 |

### MIDI Keyboard

Connect any MIDI keyboard and it will automatically be detected by PipeWire. The synthesizer supports:

- **Note On/Off**: Full velocity sensitivity
- **Control Changes**:
  - CC1 (Modulation Wheel) → LFO Rate
  - CC7 (Volume) → VCA Level
  - CC71 → Filter Resonance
  - CC73 → Filter Envelope Amount
  - CC74 → Filter Cutoff
  - CC76 → LFO to Pitch
  - CC77 → LFO to Filter
  - CC78 → PWM Amount

### Controls

#### LFO Section
- **Rate**: LFO speed (0-10 Hz range)
- **Waveform**: Triangle or Square

#### DCO (Oscillator) Section
- **LFO Amount**: Pitch vibrato intensity
- **PWM Amount**: Pulse width modulation depth
- **PWM Mode**: Manual or LFO-controlled
- **Sub Oscillator**: One octave below main oscillator
- **Noise**: White noise level

#### VCF (Filter) Section
- **HPF Cutoff**: High-pass filter frequency
- **Cutoff**: Low-pass filter frequency (20Hz - 20kHz)
- **Resonance**: Filter resonance (self-oscillates at high values)
- **Envelope Amount**: How much envelope affects filter
- **LFO Amount**: LFO modulation of filter cutoff
- **Keyboard Tracking**: Filter follows note pitch

#### VCA / Envelope Section
- **Level**: Overall output volume
- **Attack**: Envelope attack time (0-3 seconds)
- **Decay**: Envelope decay time (0-3 seconds)
- **Sustain**: Sustain level (0-100%)
- **Release**: Envelope release time (0-3 seconds)

#### Chorus Section
- **Chorus I**: 0.4Hz bucket-brigade chorus
- **Chorus II**: 0.6Hz chorus (can stack with I)

## Architecture

```
┌─────────────────────────────────────┐
│   Python GTK4/Libadwaita UI         │
│   (simplejuno/*.py)                 │
└──────────────┬──────────────────────┘
               │ ctypes bindings
               ↓
┌─────────────────────────────────────┐
│   C Audio Engine (libsimplejuno.so) │
│   ┌───────────────────────────────┐ │
│   │ Engine Core                   │ │
│   │  - Voice Management           │ │
│   │  - Parameter Control          │ │
│   │  - MIDI Processing            │ │
│   └───────────────────────────────┘ │
│   ┌───────────────────────────────┐ │
│   │ DSP Modules                   │ │
│   │  - Oscillators (polyBLEP)     │ │
│   │  - Filters (ladder, HPF)      │ │
│   │  - Envelopes (ADSR)           │ │
│   │  - LFO                        │ │
│   │  - Chorus (bucket-brigade)    │ │
│   └───────────────────────────────┘ │
└──────────────┬──────────────────────┘
               │
               ↓
┌─────────────────────────────────────┐
│   PipeWire Audio & MIDI Backend     │
│   - Real-time audio output          │
│   - MIDI input processing           │
└─────────────────────────────────────┘
```

## Project Status

### ✅ Completed (Phases 1-3)

- **Phase 1**: Core audio engine foundation
  - Basic DSP primitives
  - Voice management
  - PipeWire integration

- **Phase 2**: Complete DSP implementation
  - Full LFO modulation
  - PWM
  - Chorus effect
  - Filter envelope modulation
  - Keyboard tracking
  - MIDI input

- **Phase 3**: Python GTK4 UI
  - Full control panel
  - Real-time parameter updates
  - Keyboard and MIDI support

### 🚧 Planned Future Work

- **Phase 4**: C GTK4 UI for plugins
- **Phase 5**: LV2 plugin
- **Phase 6**: VST3 plugin
- Filter improvements (currently using simplified filter)
- Patch management (56 memory slots)
- Preset patches

## Known Issues

1. **Filter Sound**: The 4-pole ladder filter is currently simplified and may not perfectly match the original JUNO-60 sound. A more accurate IR3109 emulation is planned.

2. **GUI Refinement**: The UI uses standard Libadwaita widgets. A more skeuomorphic design with custom widgets styled to match the JUNO-60 hardware is planned.

## Contributing

Contributions are welcome! This project is GPL-3.0-or-later licensed.

## Documentation

- [MIDI Support](docs/MIDI.md) - MIDI implementation details
- [Building](docs/BUILDING.md) - Detailed build instructions (coming soon)
- [Development](docs/DEVELOPMENT.md) - Development guide (coming soon)

## License

GPL-3.0-or-later

## Acknowledgments

- Roland Corporation for the original JUNO-60 design
- The PipeWire team for excellent Linux audio infrastructure
- The GNOME project for GTK4 and Libadwaita

## Screenshots

(Screenshots coming soon - the application is fully functional!)
