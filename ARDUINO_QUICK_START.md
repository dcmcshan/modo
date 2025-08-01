# Arduino IDE Quick Start for T-Watch S3

## Step 1: Open Arduino IDE
```bash
open /Applications/Arduino\ IDE.app
```

## Step 2: Add ESP32 Board Support
1. Go to **File > Preferences**
2. In "Additional Board Manager URLs" add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Click **OK**
4. Go to **Tools > Board > Boards Manager**
5. Search for "ESP32" and install "ESP32 by Espressif Systems"

## Step 3: Install Required Libraries
Go to **Tools > Manage Libraries** and install:
- **TFT_eSPI** by Bodmer
- **LVGL** by Gabor Kiss-Vamosi
- **XPowersLib** by Lewisxhe

## Step 4: Configure TFT_eSPI
1. Find Arduino libraries folder: `~/Documents/Arduino/libraries/`
2. Navigate to `TFT_eSPI/User_Setup_Select.h`
3. Comment out: `#include <User_Setup.h>`
4. Add: `#include <User_Setups/Setup212_LilyGo_T_Watch_S3.h>`
5. Copy `Setup212_LilyGo_T_Watch_S3.h` to `TFT_eSPI/User_Setups/`

## Step 5: Add LilyGoLib
1. Copy `LilyGoLib` folder to `~/Documents/Arduino/libraries/`
2. Restart Arduino IDE

## Step 6: Select Board and Port
1. **Tools > Board > ESP32 Arduino > LilyGo T-Watch S3**
2. **Tools > Port > Select your T-Watch S3**

## Step 7: Upload Example
1. Open `simple_test.ino`
2. Click Upload (→)

## Troubleshooting
- If screen is dark: Disconnect USB, wait 10s, reconnect, press crown button
- If upload fails: Check board selection and port
- If libraries missing: Restart Arduino IDE after installing 