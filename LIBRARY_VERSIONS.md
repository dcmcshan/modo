# T-Watch S3 Library Versions

This document lists the specific tested and compatible library versions for the LilyGo T-Watch S3. **These versions are carefully tested and should not be upgraded until you confirm the hardware is working properly.**

## ⚠️ Critical Warning

**DO NOT upgrade these libraries** until you have confirmed that:
1. The T-Watch S3 display is working properly
2. All sensors are functioning correctly
3. The device boots without errors
4. Basic sketches compile and upload successfully

Arduino IDE will frequently prompt for library updates - **ignore these prompts** until you've verified everything works with the current versions.

## T-Watch S3 Tested Library Versions

The following versions are specifically tested and compatible with the T-Watch S3:

### Core Libraries
- **ESP8266Audio**: 2.0.0
- **TinyGPSPlus**: 1.1.0
- **lvgl**: 9.2.2
- **RadioLib**: 7.1.2
- **XPowersLib**: 0.2.9
- **SensorLib**: 0.3.1

### Communication Libraries
- **IRremoteESP8266**: Fork version (C++20 compatibility)
- **ESP32-BLE-Mouse**: 0.3.1 (fork version)
- **NimBLE-Arduino**: Included in LilyGoLib-ThirdParty

### Display & Graphics Libraries
- **TFT_eSPI**: 2.5.43 (with T-Watch S3 setup)
- **Adafruit BusIO**: 1.17.0
- **Adafruit GFX Library**: Included in LilyGoLib-ThirdParty
- **Adafruit SH110X**: Included in LilyGoLib-ThirdParty
- **Adafruit TCA8418**: 1.0.2

## Installation

These libraries are automatically installed when you run:

```bash
./setup_arduino_libraries.sh
```

Or manually copy from the submodule:

```bash
cp -r LilyGoLib-ThirdParty/* ~/Documents/Arduino/libraries/
```

## Troubleshooting

If you encounter issues after updating libraries:

1. **Remove the updated library** from `~/Documents/Arduino/libraries/`
2. **Reinstall the original version** from `LilyGoLib-ThirdParty/`
3. **Restart Arduino IDE**
4. **Test with a simple sketch** to verify functionality

## Version Sources

These versions are sourced from the official [LilyGoLib-ThirdParty repository](https://github.com/Xinyuan-LilyGO/LilyGoLib-ThirdParty) and the [LilyGoLib documentation](https://github.com/Xinyuan-LilyGO/LilyGoLib/blob/master/docs/third_party.md#t-watch-s3-third-party).

## ESP32 Core Version

**Required**: ESP32 Arduino Core version 3.3.0 or later

This is critical for T-Watch S3 compatibility. The older 3.2.0 version will cause "Guru Meditation Error" crashes during display initialization.

## TFT_eSPI Configuration

The TFT_eSPI library requires special configuration for the T-Watch S3:

1. Copy `Setup212_LilyGo_T_Watch_S3.h` to `TFT_eSPI/User_Setups/`
2. Update `TFT_eSPI/User_Setup_Select.h` to include:
   ```cpp
   #include <User_Setups/Setup212_LilyGo_T_Watch_S3.h>
   ```

This configuration is automatically handled by the setup script. 