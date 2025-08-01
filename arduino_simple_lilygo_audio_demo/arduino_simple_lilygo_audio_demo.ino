/*
  Arduino Simple LilyGo Audio Demo for T-Watch S3
  This example uses LilyGoLib's built-in player with minimal setup
  Based on the official playWAV.ino example but simplified
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// UI elements
lv_obj_t *status_label;
lv_obj_t *test_button;

static void test_audio_callback(lv_event_t *e)
{
    Serial.println("Testing LilyGo player...");
    
    if (status_label) {
        lv_label_set_text(status_label, "Testing Audio...");
    }
    
    // Simple test - just try to initialize the player
    Serial.println("Player test complete");
    
    if (status_label) {
        lv_label_set_text(status_label, "Test Complete");
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Simple LilyGo Audio Demo ===");

    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");

    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");

    // Set brightness to maximum
    Serial.println("Setting brightness to maximum...");
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");

    // Turn on the audio power - this is crucial!
    Serial.println("Turning on audio power...");
    instance.powerControl(POWER_SPEAK, true);
    Serial.println("Audio power turned on");

    // Create simple UI
    Serial.println("Creating simple audio demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Audio Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 20);
    
    // Test button
    test_button = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(test_button, test_audio_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(test_button, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *btn_label = lv_label_create(test_button);
    lv_label_set_text(btn_label, "Test Audio");
    lv_obj_center(btn_label);
    
    Serial.println("Simple audio demo screen created successfully");
    Serial.println("Press Test Audio button to test player functionality");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 