# Arduino IDE Setup for T-Watch S3

This guide will help you set up the T-Watch S3 with Arduino IDE using the LilyGoLib library.

## Prerequisites

1. **Arduino IDE** (version 2.0 or later recommended)
2. **T-Watch S3** hardware
3. **USB-C cable**

## Step 1: Install Arduino IDE

Download and install Arduino IDE from [arduino.cc](https://www.arduino.cc/en/software)

## Step 2: Add ESP32 Board Support

1. Open Arduino IDE
2. Go to **File > Preferences**
3. In "Additional Board Manager URLs" add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   https://espressif.github.io/arduino-esp32/package_esp32_dev_index.json
   ```
4. Click **OK**
5. Go to **Tools > Board > Boards Manager**
6. Search for "ESP32" and install "ESP32 by Espressif Systems" (version 3.3.0 or later)
7. Select **Tools > Board > ESP32 Arduino > LilyGo T-Watch S3**

## Step 3: Install Required Libraries

### Option A: Automatic Setup (Recommended)
The project includes all required third-party libraries in the `LilyGoLib-ThirdParty` submodule. These are automatically copied to your Arduino libraries directory when you run:

```bash
cp -r LilyGoLib-ThirdParty/* ~/Documents/Arduino/libraries/
```

**⚠️ CRITICAL WARNING: Library Version Compatibility**
The libraries in `LilyGoLib-ThirdParty` are specifically tested and compatible versions for the T-Watch S3. **DO NOT upgrade these libraries** until you confirm the hardware is running normally. Arduino IDE will prompt for library updates - **ignore these prompts** until you've verified everything works.

If you encounter problems after updating libraries, roll back to the versions provided in `LilyGoLib-ThirdParty`. The current tested versions can be found in the [LilyGoLib third-party documentation](https://github.com/Xinyuan-LilyGO/LilyGoLib/blob/master/docs/third_party.md#t-watch-s3-third-party).

### Option B: Manual Installation
If you prefer to install libraries manually, go to **Tools > Manage Libraries** and install:

1. **TFT_eSPI** by Bodmer
2. **LVGL** by Gabor Kiss-Vamosi
3. **XPowersLib** by Lewisxhe
4. **SensorLib** by Lewisxhe
5. **RadioLib** by Jan Gromeš
6. **IRremoteESP8266** by David Conran
7. **TinyGPSPlus** by Mikal Hart
8. **ESP8266Audio** by Earle F. Philhower, III
9. **NimBLE-Arduino** by h2zero
10. **Adafruit BusIO** by Adafruit
11. **Adafruit GFX Library** by Adafruit

## Step 4: Configure TFT_eSPI Library

**IMPORTANT**: The TFT_eSPI library needs special configuration for T-Watch S3.

1. Find your Arduino libraries folder:
   - **macOS**: `~/Documents/Arduino/libraries/`
   - **Windows**: `Documents\Arduino\libraries\`
   - **Linux**: `~/Arduino/libraries/`

2. Navigate to `TFT_eSPI/User_Setup_Select.h`

3. Comment out the default setup:
   ```cpp
   //#include <User_Setup.h>           // Default setup is root library folder
   ```

4. Add the T-Watch S3 setup:
   ```cpp
   #include <User_Setups/Setup212_LilyGo_T_Watch_S3.h>  // Setup file for LilyGo T-Watch S3
   ```

5. Copy the setup file:
   - Copy `LilyGoLib/extras/Setup212_LilyGo_T_Watch_S3.h` to `TFT_eSPI/User_Setups/`

## Step 5: Add LilyGoLib to Arduino

1. Copy the `LilyGoLib` folder to your Arduino libraries directory
2. Restart Arduino IDE

## Step 6: Upload Your First Sketch

1. Open `LilyGoLib/examples/factory/factory.ino`
2. Select the correct board: **LilyGo T-Watch S3**
3. Select the correct port (your T-Watch S3 should appear as a USB device)
4. Click **Upload**

## Step 7: Hardware Reset (if screen is dark)

If the screen remains dark after upload:

1. **Disconnect USB cable**
2. **Wait 10 seconds**
3. **Reconnect USB cable**
4. **Press the crown button for 2-3 seconds**

## Troubleshooting

### Screen is Dark
- Try the hardware reset procedure above
- Check that TFT_eSPI is properly configured
- Verify all libraries are installed

### Upload Fails
- Make sure you've selected the correct board
- Check that the device is connected and recognized
- Try pressing the crown button during upload

### Library Errors
- Ensure all required libraries are installed
- Check library versions are compatible
- Restart Arduino IDE after installing libraries

## Example Sketches

The `LilyGoLib/examples/` directory contains many examples:

- **factory/**: Complete factory demo with all features
- **helloworld/**: Simple "Hello World" example
- **sensor/**: Sensor reading examples
- **power/**: Power management examples
- **ble/**: Bluetooth Low Energy examples
- **radio/**: Radio communication examples
- **lvgl/**: LVGL graphics examples

## Next Steps

Once you have the basic setup working:

1. Try the factory demo to see all features
2. Explore the examples in each subdirectory
3. Start building your own applications
4. Check the [LilyGoLib documentation](https://github.com/Xinyuan-LilyGO/LilyGoLib) for more details

## Resources

- [LilyGoLib GitHub Repository](https://github.com/Xinyuan-LilyGO/LilyGoLib)
- [T-Watch S3 Documentation](https://github.com/Xinyuan-LilyGO/LilyGoLib/blob/master/docs/lilygo-t-watch-s3.md)
- [Arduino ESP32 Documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/) 