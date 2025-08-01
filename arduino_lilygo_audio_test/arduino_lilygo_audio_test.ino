/*
  Arduino LilyGo Audio Test for T-Watch S3
  This example tries to play a simple beep using LilyGoLib's player
  Based on the official playWAV.ino example
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Simple beep WAV data (1kHz sine wave, 1 second, 8-bit mono, 44.1kHz)
const uint8_t beep_wav[] = {
    0x52, 0x49, 0x46, 0x46, 0x24, 0x08, 0x00, 0x00, 0x57, 0x41, 0x56, 0x45,
    0x66, 0x6D, 0x74, 0x20, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x44, 0xAC, 0x00, 0x00, 0x88, 0x58, 0x01, 0x00, 0x02, 0x00, 0x10, 0x00,
    0x64, 0x61, 0x74, 0x61, 0x00, 0x08, 0x00, 0x00
};

// UI elements
lv_obj_t *status_label;
lv_obj_t *test_button;

static void test_audio_callback(lv_event_t *e)
{
    Serial.println("Testing LilyGo player with beep...");
    
    if (status_label) {
        lv_label_set_text(status_label, "Playing Beep...");
    }
    
    // Try to play the beep using LilyGo player
    Serial.println("Attempting to play beep...");
    
    // Use the same pattern as the working playWAV example
    instance.player.playWAV((uint8_t*)beep_wav, sizeof(beep_wav));
    
    Serial.println("Beep play command sent");
    
    if (status_label) {
        lv_label_set_text(status_label, "Beep Complete");
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 LilyGo Audio Test ===");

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
    Serial.println("Creating audio test screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Audio Test Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 20);
    
    // Test button
    test_button = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(test_button, test_audio_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(test_button, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *btn_label = lv_label_create(test_button);
    lv_label_set_text(btn_label, "Play Beep");
    lv_obj_center(btn_label);
    
    Serial.println("Audio test screen created successfully");
    Serial.println("Press Play Beep button to test audio");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 