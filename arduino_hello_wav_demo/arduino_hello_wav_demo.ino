/*
  Arduino Hello WAV Demo for T-Watch S3
  Based on the official LilyGoLib playWAV demo pattern
  This plays the converted hello.wav file
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include "hello_wav.h"

static void event_handler(lv_event_t *e)
{
    Serial.println("Play Hello WAV...");
    
    // Play the hello.wav file using the same pattern as the official demo
    instance.player.playWAV((uint8_t*)hello_wav, hello_wav_len);
    
    Serial.println("Hello WAV playback started");
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Hello WAV Demo ===");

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
    lv_label_set_text(label1, "Hello WAV Test");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Play Hello");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("Hello WAV demo ready - tap the button to hear 'hello'!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 