# Arduino Modo ElevenLabs Integration

This project integrates ElevenLabs Text-to-Speech API with Arduino/ESP32 for voice synthesis capabilities.

## Features

- Text-to-Speech using ElevenLabs API
- WiFi connectivity for API communication
- Audio output through I2S interface
- Support for multiple voice models
- Real-time speech synthesis

## Hardware Requirements

- ESP32 development board (or compatible)
- I2S audio amplifier (e.g., MAX98357A)
- Speaker or headphones
- WiFi connectivity

## Setup

1. Install required Arduino libraries:
   - WiFi
   - HTTPClient
   - ArduinoJson
   - ESP8266Audio (for audio playback)

2. Configure your WiFi credentials and ElevenLabs API key in `config.h`

3. Upload the sketch to your ESP32

## API Key

Your ElevenLabs API key is stored in `config.h`. Make sure to keep this secure and never commit it to version control.

## Usage

The project provides several examples:
- Basic TTS demo
- Voice selection demo
- Audio format options
- Real-time speech synthesis

## Voice Models

The project supports various ElevenLabs voice models. You can change the voice by updating the `VOICE_ID` in the configuration.

## License

MIT License
