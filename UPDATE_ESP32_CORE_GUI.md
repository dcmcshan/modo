# Update ESP32 Core via Arduino IDE GUI

## Step-by-Step Instructions

### 1. Open Arduino IDE
- Arduino IDE should now be open

### 2. Add ESP32 Board Manager URL
1. Go to **File > Preferences**
2. In the "Additional Board Manager URLs" field, add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Click **OK**

### 3. Open Boards Manager
1. Go to **Tools > Board > Boards Manager**
2. Wait for the manager to load

### 4. Find and Update ESP32
1. In the search box, type: `esp32`
2. Look for "ESP32 by Espressif Systems"
3. You should see:
   - Current version: 3.2.0
   - Latest version: 3.3.0
4. Click the **Update** button (or **Install** if not installed)
5. Wait for the download and installation to complete

### 5. Select the Updated Board
1. Go to **Tools > Board > ESP32 Arduino**
2. Select **LilyGo T-Watch S3**

### 6. Test the Update
1. Open our test sketch: `arduino_simple_test.ino`
2. Click **Upload**
3. The display should now work without crashes

## Alternative: Manual Installation

If the GUI update fails, we can try manual installation:

1. Download the ESP32 core manually from:
   https://github.com/espressif/arduino-esp32/releases

2. Extract and copy to:
   `~/Library/Arduino15/packages/esp32/hardware/esp32/`

## Troubleshooting

- If the update fails, try restarting Arduino IDE
- If download is slow, try using a different network
- If still having issues, we can try using PlatformIO instead

## Expected Result

After updating to ESP32 core 3.3.0:
- The T-Watch S3 should initialize properly
- No more "StoreProhibited" errors
- Display should show colors and text 