# STT, TTS & SFX Demo Guide

This guide explains the comprehensive demonstration of Speech-to-Text (STT), Text-to-Speech (TTS), and Sound Effects (SFX) capabilities in the arduino-modo-elevenlabs project.

## Overview

The project now includes two main demos that showcase all three audio capabilities:

1. **Basic Demo** (`stt_tts_sfx_demo.ino`) - Simulated voice commands with TTS and SFX
2. **Advanced Demo** (`advanced_stt_tts_sfx_demo.ino`) - Real microphone input with TTS and SFX

## Features

### 🎤 Speech-to-Text (STT)
- **Basic Demo**: Simulates voice command recognition
- **Advanced Demo**: Real microphone recording with audio analysis
- Supports voice commands for car sound effects

### 🗣️ Text-to-Speech (TTS)
- Uses ElevenLabs API for high-quality speech synthesis
- Responds to voice commands with natural speech
- Supports multiple voice models

### 🔊 Sound Effects (SFX)
- Car sound effects library included
- Engine sounds, horn, brakes, acceleration, etc.
- High-quality audio playback

## Available Voice Commands

Both demos support these voice commands:

| Command | Action | Response |
|---------|--------|----------|
| "hello" | Greeting | "Hello there! How can I help you today?" |
| "play horn" | Plays car horn | "Playing car horn sound!" + horn sound |
| "start engine" | Plays engine start | "Starting the engine!" + engine sound |
| "accelerate" | Plays acceleration | "Accelerating!" + acceleration sound |
| "brake" | Plays braking | "Applying brakes!" + brake sound |
| "backup" | Plays backup beep | "Backing up!" + backup sound |
| "goodbye" | Farewell | "Goodbye! Have a great day!" |
| "help" | Shows commands | Lists all available commands |

## Setup Instructions

### Prerequisites

1. **Hardware Requirements**:
   - ESP32-based device (T-Watch S3, T-LoRa-Pager, etc.)
   - Microphone (for advanced demo)
   - Speaker/audio output
   - WiFi connection

2. **Software Requirements**:
   - Arduino IDE
   - Required libraries:
     - `WiFi`
     - `HTTPClient`
     - `ArduinoJson`
     - `LilyGoLib` (for advanced demo)
     - `LV_Helper` (for advanced demo)

3. **API Setup**:
   - ElevenLabs API key (free tier available)
   - Update `config.h` with your credentials

### Configuration

1. **Update WiFi Settings**:
   ```cpp
   // In config.h
   #define WIFI_SSID "Your_WiFi_Name"
   #define WIFI_PASSWORD "Your_WiFi_Password"
   ```

2. **Update ElevenLabs API**:
   ```cpp
   // In config.h
   #define ELEVENLABS_API_KEY "your_api_key_here"
   #define ELEVENLABS_VOICE_ID "voice_id_here"
   ```

3. **Audio Pin Configuration**:
   ```cpp
   // In config.h
   #define I2S_BCLK_PIN 26
   #define I2S_LRC_PIN 25
   #define I2S_DOUT_PIN 22
   ```

## Demo Selection

### Basic Demo (`stt_tts_sfx_demo.ino`)
**Best for**: Quick testing and demonstration

**Features**:
- Simulated voice commands (no microphone required)
- Automatic command cycling every 8 seconds
- Full TTS and SFX functionality
- Simple serial output

**Usage**:
1. Upload the sketch
2. Open Serial Monitor (115200 baud)
3. Watch the demo cycle through commands automatically

### Advanced Demo (`advanced_stt_tts_sfx_demo.ino`)
**Best for**: Interactive voice control

**Features**:
- Real microphone recording
- Touch screen interface
- Audio level analysis for command recognition
- Visual feedback on device screen

**Usage**:
1. Upload the sketch
2. Wait for initialization
3. Tap the screen to start recording
4. Speak a command when prompted
5. Listen for TTS response and SFX

## How It Works

### Basic Demo Flow
```
1. Initialize → 2. Connect WiFi → 3. Cycle Commands → 4. TTS Response → 5. SFX Playback
```

### Advanced Demo Flow
```
1. Initialize → 2. Connect WiFi → 3. Wait for Touch → 4. Record Audio → 5. Analyze → 6. TTS Response → 7. SFX Playback
```

## Audio Analysis (Advanced Demo)

The advanced demo uses a simplified audio analysis approach:

1. **Recording**: 3-second audio capture
2. **Analysis**: Audio level calculation
3. **Recognition**: Pattern matching based on volume levels
4. **Response**: TTS and SFX playback

**Note**: This is a simplified simulation. Real STT would require:
- Audio preprocessing (noise reduction, normalization)
- Feature extraction (MFCC, spectrograms)
- Machine learning model (neural network)
- Cloud-based speech recognition API

## Troubleshooting

### Common Issues

1. **WiFi Connection Failed**:
   - Check SSID and password in `config.h`
   - Ensure WiFi network is 2.4GHz (not 5GHz)

2. **TTS Not Working**:
   - Verify ElevenLabs API key
   - Check internet connection
   - Monitor serial output for error messages

3. **Audio Not Playing**:
   - Check I2S pin configuration
   - Verify speaker connections
   - Ensure audio power is enabled

4. **Microphone Not Working** (Advanced Demo):
   - Check microphone initialization
   - Verify device supports PDM microphone
   - Check audio buffer allocation

### Debug Information

Both demos provide detailed serial output:
- Connection status
- Command recognition
- Audio processing steps
- Error messages

## Customization

### Adding New Commands

1. **Update command arrays**:
   ```cpp
   const char* voiceCommands[] = {
     "hello",
     "play horn",
     "your_new_command",  // Add here
     // ...
   };
   ```

2. **Add command processing**:
   ```cpp
   else if (command == "your_new_command") {
     response = "Your response here!";
     playCarSound("your_sound");  // If applicable
   }
   ```

### Adding New Sound Effects

1. **Generate sound file** using the provided tools
2. **Add to car_sounds directory**
3. **Update car_sounds_index.h**
4. **Reference in command processing**

## Performance Notes

- **Memory Usage**: ~2MB for audio buffers
- **Processing Time**: 1-3 seconds for TTS requests
- **Audio Quality**: 44.1kHz, 16-bit, MP3 format
- **Battery Impact**: High during WiFi and audio operations

## Future Enhancements

Potential improvements for the demos:

1. **Real STT Integration**:
   - Google Speech-to-Text API
   - Azure Speech Services
   - Local speech recognition models

2. **Voice Activity Detection**:
   - Automatic recording trigger
   - Noise filtering
   - Echo cancellation

3. **Enhanced UI**:
   - Animated visualizations
   - Voice waveform display
   - Command history

4. **Offline Capabilities**:
   - Local TTS synthesis
   - Pre-recorded responses
   - Edge AI processing

## Support

For issues and questions:
1. Check the troubleshooting section
2. Review serial monitor output
3. Verify hardware connections
4. Test with basic demo first

---

**Happy coding! 🚗🔊🎤**
