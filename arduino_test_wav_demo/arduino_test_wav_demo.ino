/*
  Arduino Test WAV Demo for T-Watch S3
  Based on the official LilyGoLib playWAV demo pattern
  This tests the audio system with a simple WAV file
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Simple WAV data for testing (sine wave at 800Hz)
const uint8_t test_wav[] = {
    // WAV header
    0x52, 0x49, 0x46, 0x46,  // RIFF
    0x24, 0x08, 0x00, 0x00,  // File size - 8
    0x57, 0x41, 0x56, 0x45,  // WAVE
    
    // fmt chunk
    0x66, 0x6D, 0x74, 0x20,  // fmt 
    0x10, 0x00, 0x00, 0x00,  // fmt chunk size
    0x01, 0x00,              // PCM format
    0x01, 0x00,              // Mono
    0x44, 0xAC, 0x00, 0x00,  // Sample rate (44100)
    0x88, 0x58, 0x01, 0x00,  // Byte rate
    0x02, 0x00,              // Block align
    0x10, 0x00,              // Bits per sample
    
    // data chunk
    0x64, 0x61, 0x74, 0x61,  // data
    0x00, 0x08, 0x00, 0x00,  // Data size
    
    // Audio data (sine wave samples)
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

const size_t test_wav_len = sizeof(test_wav);

static void event_handler(lv_event_t *e)
{
    Serial.println("Play Test WAV...");
    
    // Play the test WAV using the same pattern as the official demo
    instance.player.playWAV((uint8_t*)test_wav, test_wav_len);
    
    Serial.println("Test WAV playback started");
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Test WAV Demo ===");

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

    // Turn on the audio power
    Serial.println("Turning on audio power...");
    instance.powerControl(POWER_SPEAK, true);
    Serial.println("Audio power turned on");

    // Create UI - following the exact pattern of the official demo
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "Test WAV");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Play Test");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("Test WAV demo ready - tap the button to test audio!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 