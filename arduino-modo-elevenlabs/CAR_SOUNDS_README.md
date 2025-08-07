# Car Sounds for Arduino Modo ElevenLabs

This module provides realistic car sound effects for the Arduino Modo ElevenLabs project. The sounds are generated using audio synthesis and can be played through the ESP32's I2S interface.

## Available Car Sounds

The following car sounds are available:

- **ignition**: Engine ignition sound (2.0s)
- **acceleration**: Engine acceleration sound (3.0s)
- **braking**: Brake application sound (1.5s)
- **backup**: Backup beeper sound (2.0s)
- **idling**: Engine idling sound (4.0s)
- **engine_start**: Engine startup sequence (3.0s)
- **gear_shift**: Gear shift sound (0.5s)
- **horn**: Car horn sound (1.0s)
- **tire_screech**: Tire screeching sound (2.0s)

## Setup

### 1. Install Python Dependencies

```bash
pip install -r requirements_python.txt
```

### 2. Generate Car Sounds

Generate all car sounds:
```bash
python3 car_sounds_generator.py --all --create-index
```

Generate a specific sound:
```bash
python3 car_sounds_generator.py --sound ignition
```

List available sounds:
```bash
python3 car_sounds_generator.py --list
```

### 3. Arduino Integration

The generated sounds are automatically converted to Arduino header files (.h) that can be included in your Arduino sketches.

## Usage

### Basic Usage

```cpp
#include "car_sounds/car_sounds_index.h"

// Play a specific sound
soundPlayer.playSound("ignition");
soundPlayer.playSound("acceleration");
soundPlayer.playSound("braking");
```

### Advanced Usage

```cpp
// Play by index
soundPlayer.playSoundByIndex(0);  // ignition
soundPlayer.playSoundByIndex(1);  // acceleration

// List all available sounds
soundPlayer.listSounds();

// Play next sound in sequence
soundPlayer.playNextSound();
```

## Sound Characteristics

Each sound is carefully crafted with specific characteristics:

### Ignition
- **Duration**: 2.0 seconds
- **Frequencies**: 80Hz, 120Hz, 200Hz
- **Envelope**: Attack-decay
- **Description**: Realistic engine ignition with initial burst and gradual decay

### Acceleration
- **Duration**: 3.0 seconds
- **Frequencies**: 100Hz, 150Hz, 250Hz, 400Hz
- **Envelope**: Ramp up
- **Description**: Engine revving up with increasing intensity

### Braking
- **Duration**: 1.5 seconds
- **Frequencies**: 200Hz, 300Hz, 500Hz
- **Envelope**: Ramp down
- **Description**: Brake application with decreasing intensity

### Backup
- **Duration**: 2.0 seconds
- **Frequencies**: 400Hz, 600Hz, 800Hz
- **Envelope**: Pulse
- **Description**: Backup beeper with pulsing effect

### Idling
- **Duration**: 4.0 seconds
- **Frequencies**: 60Hz, 90Hz, 120Hz
- **Envelope**: Steady with variation
- **Description**: Engine idling with slight variations

### Engine Start
- **Duration**: 3.0 seconds
- **Frequencies**: 50Hz, 100Hz, 150Hz, 200Hz
- **Envelope**: Startup sequence
- **Description**: Complete engine startup from ignition to idle

### Gear Shift
- **Duration**: 0.5 seconds
- **Frequencies**: 300Hz, 500Hz, 700Hz
- **Envelope**: Quick attack/release
- **Description**: Quick gear shift sound

### Horn
- **Duration**: 1.0 seconds
- **Frequencies**: 400Hz, 500Hz
- **Envelope**: Square wave
- **Description**: Car horn using square wave synthesis

### Tire Screech
- **Duration**: 2.0 seconds
- **Frequencies**: Noise-based
- **Envelope**: Noise burst with fade
- **Description**: Tire screeching using filtered noise

## File Structure

```
car_sounds/
├── ignition.h          # Engine ignition sound
├── acceleration.h      # Engine acceleration sound
├── braking.h          # Brake application sound
├── backup.h           # Backup beeper sound
├── idling.h           # Engine idling sound
├── engine_start.h     # Engine startup sequence
├── gear_shift.h       # Gear shift sound
├── horn.h             # Car horn sound
├── tire_screech.h     # Tire screeching sound
└── car_sounds_index.h # Index file with all sounds
```

## Customization

### Modifying Sound Parameters

Edit the `car_sounds` dictionary in `car_sounds_generator.py` to modify:

- Duration
- Frequencies
- Envelope types
- Descriptions

### Adding New Sounds

1. Add a new entry to the `car_sounds` dictionary
2. Define the sound parameters
3. Run the generator to create the new sound

Example:
```python
"new_sound": {
    "duration": 1.5,
    "frequencies": [200, 400, 600],
    "envelope": "attack_decay",
    "description": "Custom sound description"
}
```

### Envelope Types

Available envelope types:
- `attack_decay`: Quick attack, slow decay
- `ramp_up`: Gradual increase
- `ramp_down`: Gradual decrease
- `pulse`: Pulsing effect
- `steady`: Steady with slight variation
- `startup`: Startup sequence
- `quick`: Quick attack and release
- `square`: Square wave envelope
- `noise_burst`: Noise burst with fade

## Integration with ElevenLabs

The car sounds can be combined with ElevenLabs TTS for a complete audio experience:

```cpp
// Play car sound
soundPlayer.playSound("ignition");

// Follow with TTS
textToSpeech("Engine started successfully. Ready to drive.");
```

## Troubleshooting

### Common Issues

1. **No sound output**: Check I2S pin configuration
2. **Distorted audio**: Verify sample rate and bit depth settings
3. **Memory issues**: Reduce sound duration or frequency count
4. **Python errors**: Install required dependencies

### Debug Commands

```cpp
// Enable debug output
Serial.begin(115200);

// List available sounds
soundPlayer.listSounds();

// Check sound parameters
Serial.printf("Sound count: %d\n", car_sounds_count);
```

## Performance Considerations

- Each sound is stored as a 16-bit PCM array
- Memory usage varies by sound duration
- I2S buffer size affects playback smoothness
- Consider using external flash for large sound libraries

## License

MIT License - See main project license
