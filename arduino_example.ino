/*
  Simple T-Watch S3 Arduino Example
  This example demonstrates basic functionality of the T-Watch S3
  using the LilyGoLib library.
*/

#include <LilyGoLib.h>

void setup() {
  // Initialize the watch
  watch.begin();
  
  // Set display rotation (0-3)
  watch.setRotation(2);
  
  // Set brightness (0-255)
  watch.setBrightness(255);
  
  // Clear screen
  watch.fillScreen(TFT_BLACK);
  
  // Set text properties
  watch.setTextColor(TFT_WHITE);
  watch.setTextSize(2);
  
  // Display welcome message
  watch.setCursor(10, 10);
  watch.println("T-Watch S3");
  watch.println("Arduino Test");
  
  // Display battery info
  watch.setTextSize(1);
  watch.setCursor(10, 80);
  watch.printf("Battery: %.2fV", watch.getBattVoltage());
  watch.setCursor(10, 100);
  watch.printf("Percent: %d%%", watch.getBatteryPercent());
  
  // Display time
  watch.setCursor(10, 120);
  watch.println("Time: Starting...");
  
  Serial.begin(115200);
  Serial.println("T-Watch S3 Arduino Example Started");
}

void loop() {
  // Update time display
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 1000) {
    lastUpdate = millis();
    
    // Get current time
    RTC_Date date = watch.getDateTime();
    
    // Display time
    watch.fillRect(10, 120, 200, 20, TFT_BLACK);
    watch.setCursor(10, 120);
    watch.printf("Time: %02d:%02d:%02d", date.hour, date.minute, date.second);
    
    // Update battery info
    watch.fillRect(10, 80, 200, 40, TFT_BLACK);
    watch.setCursor(10, 80);
    watch.printf("Battery: %.2fV", watch.getBattVoltage());
    watch.setCursor(10, 100);
    watch.printf("Percent: %d%%", watch.getBatteryPercent());
    
    Serial.printf("Time: %02d:%02d:%02d, Battery: %.2fV (%d%%)\n", 
                  date.hour, date.minute, date.second, 
                  watch.getBattVoltage(), watch.getBatteryPercent());
  }
  
  // Check for touch input
  if (watch.getTouch()) {
    // Flash screen when touched
    watch.fillScreen(TFT_YELLOW);
    delay(100);
    watch.fillScreen(TFT_BLACK);
    
    // Redraw text
    watch.setTextColor(TFT_WHITE);
    watch.setTextSize(2);
    watch.setCursor(10, 10);
    watch.println("T-Watch S3");
    watch.println("Arduino Test");
    
    Serial.println("Screen touched!");
  }
  
  delay(100);
} 