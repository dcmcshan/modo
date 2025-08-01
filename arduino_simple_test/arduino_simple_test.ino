/*
  Arduino Simple Test for T-Watch S3
  This example uses LilyGoLib with LVGL
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== T-Watch S3 Arduino Test ===");
  
  // Initialize the watch
  Serial.println("Initializing watch...");
  instance.begin();
  Serial.println("Watch initialized successfully");
  
  // Initialize LVGL
  Serial.println("Initializing LVGL...");
  beginLvglHelper(instance);
  Serial.println("LVGL initialized successfully");
  
  // Set brightness to maximum
  instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
  Serial.println("Brightness set to maximum");
  
  // Create a simple test screen
  Serial.println("Creating test screen...");
  
  // Create a label with test text
  lv_obj_t *label = lv_label_create(lv_screen_active());
  lv_label_set_text(label, "T-Watch S3 Test");
  lv_obj_center(label);
  
  // Create a second label
  lv_obj_t *label2 = lv_label_create(lv_screen_active());
  lv_label_set_text(label2, "Display Working!");
  lv_obj_align_to(label2, label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
  
  // Create a third label
  lv_obj_t *label3 = lv_label_create(lv_screen_active());
  lv_label_set_text(label3, "LilyGoLib + LVGL");
  lv_obj_align_to(label3, label2, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
  
  Serial.println("Test screen created successfully");
  Serial.println("Color test complete. Display should show test text.");
}

void loop() {
  // LVGL task processing should be placed in the loop function
  lv_timer_handler();
  delay(2);
} 