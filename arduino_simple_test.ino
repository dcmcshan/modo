/*
  Arduino Simple Test for T-Watch S3
  This example uses LilyGoLib and should work with Arduino IDE
*/

#include <LilyGoLib.h>

void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== T-Watch S3 Arduino Test ===");
  
  // Initialize the watch
  Serial.println("Initializing watch...");
  instance.begin();
  Serial.println("Watch initialized successfully");
  
  // Set display rotation
  instance.setRotation(2);
  Serial.println("Rotation set to 2");
  
  // Set brightness to maximum
  instance.setBrightness(255);
  Serial.println("Brightness set to maximum");
  
  // Clear screen to black
  instance.fillScreen(TFT_BLACK);
  Serial.println("Screen cleared to BLACK");
  delay(2000);
  
  // Fill screen with white
  instance.fillScreen(TFT_WHITE);
  Serial.println("Screen filled with WHITE");
  delay(2000);
  
  // Fill screen with red
  instance.fillScreen(TFT_RED);
  Serial.println("Screen filled with RED");
  delay(2000);
  
  // Fill screen with green
  instance.fillScreen(TFT_GREEN);
  Serial.println("Screen filled with GREEN");
  delay(2000);
  
  // Fill screen with blue
  instance.fillScreen(TFT_BLUE);
  Serial.println("Screen filled with BLUE");
  delay(2000);
  
  Serial.println("Color test complete. Starting text test...");
}

void loop() {
  // Display system information
  instance.fillScreen(TFT_BLACK);
  instance.setTextColor(TFT_WHITE);
  instance.setTextSize(1);
  instance.setCursor(0, 0);
  
  instance.println("T-Watch S3 Test");
  instance.println("===============");
  instance.printf("Battery: %.2fV\n", instance.getBattVoltage());
  instance.printf("Percent: %d%%\n", instance.getBatteryPercent());
  
  Serial.println("System info displayed");
  delay(5000);
  
  // Simple text display
  instance.fillScreen(TFT_BLACK);
  instance.setTextColor(TFT_WHITE);
  instance.setTextSize(2);
  instance.setCursor(10, 10);
  instance.println("T-Watch S3");
  instance.println("Display Test");
  instance.println("Working!");
  
  Serial.println("Text displayed: T-Watch S3 Display Test Working!");
  delay(5000);
} 