/*
 * Simple I2C Display Test for M5 Atom S3R
 * Tests I2C communication and OLED display without M5AtomS3 library
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Port A I2C pins for M5 Atom S3R
#define I2C_SDA 1  // Port A SDA
#define I2C_SCL 2  // Port A SCL

// Create custom TwoWire instance for Port A
TwoWire I2CPortA = TwoWire(0);

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &I2CPortA, OLED_RESET);

void setup() {
  Serial.begin(115200);
  Serial.println("M5 Atom S3R I2C Display Test Starting...");
  
  // Initialize I2C on Port A using TwoWire
  I2CPortA.begin(I2C_SDA, I2C_SCL);
  Serial.println("I2C initialized on Port A (SDA: GPIO1, SCL: GPIO2)");
  
  // Scan for I2C devices
  Serial.println("Scanning for I2C devices...");
  int deviceCount = 0;
  for (byte address = 1; address < 127; address++) {
    I2CPortA.beginTransmission(address);
    byte error = I2CPortA.endTransmission();
    
    if (error == 0) {
      Serial.print("I2C device found at address 0x");
      if (address < 16) Serial.print("0");
      Serial.println(address, HEX);
      deviceCount++;
    }
  }
  
  if (deviceCount == 0) {
    Serial.println("No I2C devices found!");
  }
  
  // Try to initialize OLED display
  Serial.print("Attempting to initialize OLED at address 0x");
  Serial.println(SCREEN_ADDRESS, HEX);
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("❌ SSD1306 allocation failed!"));
    Serial.println("Possible issues:");
    Serial.println("1. OLED not connected");
    Serial.println("2. Wrong I2C address (try 0x3D)");
    Serial.println("3. Wiring issue");
    Serial.println("4. Power issue");
    
    // Try alternative address
    Serial.println("Trying alternative address 0x3D...");
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
      Serial.println(F("❌ Also failed at 0x3D"));
      Serial.println("OLED display not detected!");
    } else {
      Serial.println(F("✅ Found OLED at address 0x3D!"));
      flipDisplay();
      testDisplay();
    }
  } else {
    Serial.println(F("✅ SSD1306 OLED initialized successfully!"));
    flipDisplay();
    testDisplay();
  }
}

void loop() {
  // Cycle through test patterns every 3 seconds
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 3000) {
    lastUpdate = millis();
    cycleTestPattern();
  }
  
  delay(100);
}

void flipDisplay() {
  Serial.println("Flipping display orientation...");
  display.ssd1306_command(SSD1306_SEGREMAP | 0x01);  // Flip horizontally (fix mirroring)
  display.ssd1306_command(SSD1306_COMSCANINC);       // Flip vertically (fix vertical mirroring)
  display.ssd1306_command(SSD1306_SEGREMAP | 0x00);  // Flip horizontally again
  Serial.println("Display flipped horizontally twice and vertically!");
}

void testDisplay() {
  Serial.println("Running display tests...");
  
  // Test 1: Clear and show
  display.clearDisplay();
  display.display();
  delay(500);
  
  // Test 2: Fill screen
  display.fillScreen(WHITE);
  display.display();
  delay(500);
  
  // Test 3: Draw text
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("M5 Atom S3R");
  display.println("I2C Test");
  display.println("Working!");
  display.display();
  delay(1000);
  
  // Test 4: Draw shapes
  display.clearDisplay();
  display.drawRect(0, 0, 128, 32, WHITE);
  display.fillCircle(64, 16, 8, WHITE);
  display.display();
  delay(1000);
  
  Serial.println("Display tests completed!");
}

void cycleTestPattern() {
  static int testNum = 0;
  testNum = (testNum + 1) % 4;
  
  display.clearDisplay();
  
  switch (testNum) {
    case 0:
      // Pattern 1: Text
      display.setTextSize(1);
      display.setTextColor(WHITE);
      display.setCursor(10, 10);
      display.println("Test Pattern 1");
      display.println("Text Display");
      break;
      
    case 1:
      // Pattern 2: Grid
      for (int i = 0; i < 128; i += 16) {
        display.drawLine(i, 0, i, 32, WHITE);
      }
      for (int i = 0; i < 32; i += 8) {
        display.drawLine(0, i, 128, i, WHITE);
      }
      break;
      
    case 2:
      // Pattern 3: Circles
      display.drawCircle(32, 16, 12, WHITE);
      display.fillCircle(96, 16, 8, WHITE);
      break;
      
    case 3:
      // Pattern 4: Bars
      for (int i = 0; i < 8; i++) {
        display.fillRect(i * 16, 0, 8, 32, WHITE);
      }
      break;
  }
  
  display.display();
  Serial.print("Showing test pattern ");
  Serial.println(testNum + 1);
}