# Modo: Modular Kids Toy Vehicle

## Project Overview

Modo is an innovative modular kids toy vehicle that reimagines traditional toy cars through intelligent, interactive technology integration. The project proposes using off-the-shelf components that can be seamlessly integrated into modular plastic vehicle components.

## Tech Integration Components

### Vehicle Grill Module (Front)
- **Component**: Waveshare ESP32-S3-LCD-1.47B
- **Display**: 1.47" IPS LCD, 240×240 resolution, capacitive touch
- **Power**: USB-C powered (no internal battery)
- **Function**: Vehicle "face" with animated eyes (headlights), expressions, personality

### Vehicle Bonnet Module (Top)  
- **Component**: LilyGo T-Watch S3
- **Display**: 1.9" AMOLED, 240×536 resolution, capacitive touch
- **Power**: Built-in Li-ion battery with AXP2101 power management
- **Connectivity**: WiFi, Bluetooth BLE V5.0
- **Sensors**: BMA423 3-axis accelerometer, microphone, haptic feedback
- **Audio**: MAX98357A speaker for realistic vehicle sounds
- **IR Communication**: IR12-21C infrared LED transmitter for vehicle interaction
- **Function**: Engine animation, motion-responsive audio, sensor hub, vehicle communication

### Vehicle Tail Module (Rear)
- **Component**: Waveshare ESP32-S3-LCD-1.47B
- **Display**: 1.47" IPS LCD, 240×240 resolution, capacitive touch
- **Power**: USB-C powered (no internal battery)
- **Function**: Taillights, license plate, brake lights, rear animations

## Key Features

- **Modular Design**: Easy component replacement and upgrades
- **Non-Motorized**: Encourages manual play and imagination
- **Interactive Displays**: Three touch-sensitive screens for comprehensive interaction
- **Vehicle Personality**: Animated eyes, expressions, and character development
- **Engine Animation**: Visual engine simulation with motion-responsive audio
- **Realistic Sounds**: Engine noises, brake squeals, backup alarms based on IMU motion
- **Lighting System**: Dynamic taillights, brake lights, and license plate
- **Motion Responsive**: All features respond to actual vehicle movement
- **Sensor Integration**: Motion detection, environmental sensing
- **Connectivity**: WiFi, Bluetooth, ESP-NOW for local multi-vehicle play
- **IR Communication**: Infrared transmitter for vehicle interaction and potential laser tag
- **Educational Value**: STEM learning through interactive play

## Development Resources

### T-Watch S3 Libraries
The project includes three official LilyGo libraries as Git submodules:

#### TTGO_TWatch_Library (PlatformIO)
- **Location**: `TTGO_TWatch_Library/`
- **Source**: [Xinyuan-LilyGO/TTGO_TWatch_Library](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library/tree/t-watch-s3)
- **Contents**: PlatformIO examples, schematics, documentation
- **Update**: `git submodule update --remote` to get latest changes

#### LilyGoLib (Arduino IDE)
- **Location**: `LilyGoLib/`
- **Source**: [Xinyuan-LilyGO/LilyGoLib](https://github.com/Xinyuan-LilyGO/LilyGoLib)
- **Contents**: Arduino IDE examples, LVGL UI components, sensor examples
- **Setup**: See `ARDUINO_SETUP.md` for detailed Arduino IDE setup instructions

#### LilyGoLib-ThirdParty (Required Libraries)
- **Location**: `LilyGoLib-ThirdParty/`
- **Source**: [Xinyuan-LilyGO/LilyGoLib-ThirdParty](https://github.com/Xinyuan-LilyGO/LilyGoLib-ThirdParty)
- **Contents**: All required third-party libraries for T-Watch S3 development
- **Includes**: LVGL, XPowersLib, SensorLib, RadioLib, ESP8266Audio, IRremoteESP8266, TinyGPSPlus, NimBLE-Arduino, and more
- **Setup**: Run `./setup_arduino_libraries.sh` to automatically install all libraries
- **⚠️ Important**: These are tested versions - **DO NOT upgrade** until hardware is confirmed working
- **Versions**: See `LIBRARY_VERSIONS.md` for specific tested versions

### Documentation

### Tech Integration Proposal
The comprehensive technical proposal is available in AsciiDoc format for PDF generation:

- **Source**: `tech_integration_proposal.adoc`
- **Build Script**: `build_pdf.sh`

### MVP Proposal
A focused one-month rapid prototype proposal:

- **Source**: `mvp_proposal.adoc`
- **Build Script**: `build_mvp_pdf.sh`
- **Scope**: $5,000 budget, 4-week timeline
- **Focus**: Core functionality with existing hardware

### Building the PDF

1. Install asciidoctor-pdf:
   ```bash
   gem install asciidoctor-pdf
   ```

2. Run the build script:
   ```bash
   chmod +x build_pdf.sh
   ./build_pdf.sh
   ```

3. The PDF will be generated as `tech_integration_proposal.pdf`

## Development Phases

1. **Rapid Prototype** (Weeks 1-4): Basic firmware and communication
2. **Core Features** (Weeks 5-8): Sensor integration and UI development  
3. **Advanced Features** (Weeks 9-12): Cloud connectivity and educational content
4. **Production Prep** (Weeks 13-16): Testing, validation, and launch preparation

## Target Market

- **Primary**: Children ages 3-12
- **Secondary**: Parents seeking educational, interactive toys
- **Tertiary**: Educational institutions and makerspaces

## Product Tiers

### Basic Version
- Three ESP32-S3 modules (grill, bonnet, tail)
- Basic touch interaction and animations
- Essential connectivity features
- Motion-responsive lighting

### Standard Version
- Full IMU sensor suite with motion detection
- Enhanced engine animation with realistic sounds
- Audio feedback capabilities
- Motion-responsive lighting and sounds

### Premium Version
- Complete vehicle personality system
- Full sensor suite and advanced animations
- Haptic feedback for tactile responses
- Comprehensive motion-responsive features

## Safety & Compliance

All components and designs meet or exceed child safety standards:
- IP54 water and dust resistance
- Food-grade materials and rounded edges
- Impact-resistant design
- Parental controls and content filtering

## Contact

For more information about the Modo project, please refer to the technical proposal document. 