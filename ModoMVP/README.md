# Modo MVP - Complete Audio Demo

## Overview
The Modo MVP demo implements a complete audio system for the M5AtomS3R with EchoBase module, featuring:

- **Ignition sound on power on** - Plays when the system starts
- **Vroom sound on motion** - Triggers when motion is detected via IMU
- **Shutdown sound on power off** - Plays when power off is detected

## Features

### Audio System
- **Ignition Sound**: Plays automatically when the system powers on
- **Motion Detection**: Uses BMI270 IMU to detect acceleration changes
- **Vroom Sound**: Plays when motion is detected (with volume scaling based on acceleration)
- **Shutdown Sound**: Plays when power off is detected (button held for 3+ seconds)

### Visual System
- **Emotive Eyes**: 128x32 OLED display with animated eyes that track motion
- **Eye Animation**: Eyes follow IMU pitch/roll/yaw data
- **Blinking**: Random blinking animation for realistic effect
- **Status Display**: Shows system status, acceleration, and motion detection

### Hardware Requirements
- M5AtomS3R with EchoBase module
- 128x32 I2C OLED display (SSD1306)
- BMI270 9DOF IMU (built-in)
- G41 button for manual control

## Pin Configuration

```cpp
// I2C Pin Configuration
#define OLED_SDA_PIN 1
#define OLED_SCL_PIN 2
#define BMI270_SDA_PIN 45
#define BMI270_SCL_PIN 0
#define ECHOBASE_SDA_PIN 38
#define ECHOBASE_SCL_PIN 39

// Button Configuration
#define BUTTON_PIN 41
```

## Audio Files

The system includes three audio files:

1. **ignition_clean_v3.h** - Engine ignition sound (1.48 seconds)
2. **voice_vroom.h** - Engine vroom sound (3.00 seconds)
3. **engine_shutdown.h** - Engine shutdown sound (1.50 seconds)

All audio files are 44.1kHz, 16-bit, mono PCM format.

## Usage

### Power On
1. Power on the M5AtomS3R
2. The system automatically plays the ignition sound
3. Eyes appear on the OLED display
4. System is ready for motion detection

### Motion Detection
- Move or tilt the device to trigger vroom sounds
- Volume scales with acceleration magnitude
- Motion cooldown prevents excessive audio playback

### Power Off
- Hold the G41 button for 3+ seconds
- System plays shutdown sound
- Display shows "POWER OFF" message
- System shuts down

### Manual Control
- Press G41 button briefly to start/stop the system
- Useful for testing or manual control

## Technical Details

### Motion Detection
- Uses BMI270 IMU acceleration data
- Calculates acceleration magnitude: `sqrt(accelX² + accelY² + accelZ²)`
- Triggers on acceleration change > 0.5 threshold
- 500ms cooldown between triggers

### Audio System
- Uses M5EchoBase for audio playback
- Volume scaling: 30-75% based on acceleration
- Non-blocking audio playback
- Error handling for audio failures

### Eye Animation
- 20 FPS update rate
- Smooth interpolation for eye movement
- Random blinking every 2-5 seconds
- Expression changes every 3 seconds

## Troubleshooting

### Audio Issues
- Check EchoBase connections (SDA: 38, SCL: 39)
- Verify audio files are present in ModoMVP directory
- Check speaker volume settings

### Display Issues
- Check OLED connections (SDA: 1, SCL: 2)
- Verify I2C address (0x3C or 0x3D)
- Check power supply

### Motion Detection Issues
- Check IMU connections (SDA: 45, SCL: 0)
- Verify BMI270 initialization
- Check acceleration thresholds

## File Structure

```
ModoMVP/
├── ModoMVP.ino              # Main Arduino sketch
├── ignition_clean_v3.h      # Ignition sound data
├── voice_vroom.h            # Vroom sound data
├── engine_shutdown.h        # Shutdown sound data
└── README.md               # This file
```

## Dependencies

- M5AtomS3 library
- Adafruit GFX Library
- Adafruit SSD1306
- SparkFun BMI270 Arduino Library
- M5EchoBase library

## Build and Upload

1. Open `ModoMVP.ino` in Arduino IDE
2. Install required libraries
3. Select M5AtomS3R board
4. Upload to device
5. Monitor serial output for status messages

## Serial Output

The system provides detailed serial output including:
- Initialization status
- Audio playback results
- Motion detection events
- System status updates
- Error messages

## Customization

### Audio Thresholds
```cpp
#define MOTION_THRESHOLD 0.5     // Acceleration threshold for motion
#define VROOM_VOLUME_BASE 30     // Base volume for vroom sounds
#define VROOM_VOLUME_MAX 75      // Maximum volume for vroom sounds
```

### Timing
```cpp
#define VROOM_INTERVAL 1000      // Vroom sound interval (ms)
#define MOTION_COOLDOWN 500      // Motion detection cooldown (ms)
#define EYE_UPDATE_INTERVAL 50   // Eye animation update rate (ms)
```

## License

This project is part of the Modo project. See the main project repository for license information.