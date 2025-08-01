/*
  Arduino Sound Test for T-Watch S3
  This example uses LilyGoLib with LVGL and audio playback
  Touch the screen to play a beep sound
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <ESP8266Audio.h>

// Audio objects
AudioGenerator *audio;
AudioFileSourcePROGMEM *in;
AudioOutputI2S *out;

// Include the generated beep data
#include "beep_data.h"

static void touch_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        Serial.println("Touch detected! Playing beep sound...");
        
        // Create audio objects
        in = new AudioFileSourcePROGMEM(beep_wav, sizeof(beep_wav));
        out = new AudioOutputI2S();
        audio = new AudioGeneratorWAV();
        
        // Start playing
        audio->begin(in, out);
        
        // Update the label to show we're playing
        lv_obj_t *label = lv_obj_get_child(lv_screen_active(), 1); // Get the second label
        if (label) {
            lv_label_set_text(label, "Playing Sound...");
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 Sound Test ===");
    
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
    
    // Create the main screen
    Serial.println("Creating sound test screen...");
    
    // Create a title label
    lv_obj_t *title_label = lv_label_create(lv_screen_active());
    lv_label_set_text(title_label, "Sound Test");
    lv_obj_center(title_label);
    
    // Create a status label
    lv_obj_t *status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Touch to Play Beep");
    lv_obj_align_to(status_label, title_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create a button for better touch interaction
    lv_obj_t *btn = lv_button_create(lv_screen_active());
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align_to(btn, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    lv_obj_add_event_cb(btn, touch_event_cb, LV_EVENT_CLICKED, NULL);
    
    // Add label to button
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "PLAY SOUND");
    lv_obj_center(btn_label);
    
    // Also add touch event to the whole screen
    lv_obj_add_event_cb(lv_screen_active(), touch_event_cb, LV_EVENT_CLICKED, NULL);
    
    Serial.println("Sound test screen created successfully");
    Serial.println("Touch the screen or button to play beep sound");
}

void loop() {
    // Handle audio playback
    if (audio && audio->isRunning()) {
        if (!audio->loop()) {
            audio->stop();
            delete audio;
            delete in;
            delete out;
            audio = nullptr;
            in = nullptr;
            out = nullptr;
            
            // Update the status label
            lv_obj_t *label = lv_obj_get_child(lv_screen_active(), 1); // Get the second label
            if (label) {
                lv_label_set_text(label, "Touch to Play Beep");
            }
            Serial.println("Sound playback finished");
        }
    }
    
    // LVGL task processing
    lv_timer_handler();
    delay(2);
} 