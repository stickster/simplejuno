# MIDI Input Support

SimpleJuno now supports MIDI input via PipeWire, allowing you to play the synthesizer using MIDI keyboards and controllers.

## Features

### MIDI Note Messages
- **Note On**: Triggers voice allocation and envelope
- **Note Off**: Releases the voice
- **Velocity Sensitivity**: Mapped to VCA level (louder notes with higher velocity)

### MIDI Control Change (CC) Mapping

The following MIDI CC messages are mapped to synthesizer parameters:

| CC Number | Parameter | Description |
|-----------|-----------|-------------|
| 1 | LFO Rate | Modulation wheel - controls LFO speed |
| 7 | VCA Level | Volume control |
| 71 | VCF Resonance | Filter resonance amount |
| 73 | VCF Envelope | Filter envelope modulation depth |
| 74 | VCF Frequency | Filter cutoff frequency |
| 76 | DCO LFO | LFO modulation to oscillator pitch |
| 77 | VCF LFO | LFO modulation to filter cutoff |
| 78 | DCO PWM | Pulse width modulation amount |

## Testing

### Running the MIDI Test Program

```bash
cd /home/pfrields/Projects/simplejuno
./build/src/test_midi
```

This will:
1. Initialize the synthesis engine
2. Create audio output via PipeWire
3. Create MIDI input via PipeWire
4. Wait for MIDI input from any connected device

### Connecting a MIDI Device

The PipeWire MIDI backend will automatically discover and connect to available MIDI input devices. Simply:

1. Connect your MIDI keyboard or controller
2. Run the test program
3. PipeWire will handle the connection automatically

You can also manually manage connections using tools like:
- `pw-link` (command line)
- `qpwgraph` (GUI patchbay)
- `helvum` (GUI patchbay)

### Example: Using qpwgraph

```bash
# Install qpwgraph if not already installed
sudo dnf install qpwgraph

# Run the test program in one terminal
./build/src/test_midi

# In another terminal, launch qpwgraph
qpwgraph
```

In qpwgraph, you'll see:
- Your MIDI device listed under "MIDI" outputs
- "SimpleJuno MIDI In" listed under "MIDI" inputs
- Connect your device to SimpleJuno by dragging a connection

## Integration

To integrate MIDI support into your own code:

```c
#include "simplejuno/engine.h"
#include <pipewire/pipewire.h>

/* Create engine */
SJEngine* engine = sj_engine_new(48000.0f);

/* Create audio backend */
PipeWireBackend* audio = pipewire_backend_new(engine, 48000.0f);
struct pw_main_loop* main_loop = pipewire_backend_get_loop(audio);
struct pw_loop* loop = pw_main_loop_get_loop(main_loop);

/* Create MIDI backend */
PipeWireMidiBackend* midi = pipewire_midi_backend_new(loop, engine);

/* Run main loop */
while (running) {
    pw_loop_iterate(loop, 1000);
}

/* Cleanup */
pipewire_midi_backend_free(midi);
pipewire_backend_free(audio);
sj_engine_free(engine);
```

## Implementation Details

### MIDI Message Processing

The MIDI implementation consists of two parts:

1. **Low-level PipeWire MIDI backend** ([pipewire_midi.c](../src/audio/pipewire_midi.c))
   - Receives raw MIDI bytes from PipeWire
   - Parses MIDI message sequences
   - Passes messages to the engine

2. **MIDI message parser** ([midi.c](../src/engine/midi.c))
   - Parses MIDI message bytes
   - Maps MIDI messages to engine functions
   - Handles note on/off and control changes

### Message Flow

```
MIDI Device → PipeWire → pipewire_midi.c → midi.c → SJEngine
                                ↓
                        Raw MIDI bytes
                                ↓
                        Parsed messages
                                ↓
                        Engine API calls
```

## Future Enhancements

Possible future additions:
- Pitch bend support
- Program change for patch selection
- Aftertouch/channel pressure
- MIDI clock sync for LFO
- MIDI learn for custom CC mapping
- Multiple MIDI channel support
