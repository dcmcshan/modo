/*
  Hello MP3 Max Volume Demo for T-Watch S3
  Plays the hello.mp3 file at maximum volume
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <mp3dec.h>
#include <ESP_I2S.h>
#include "hello_mp3.h"

// MP3 decoder variables
#define MAX_NCHAN 2
#define MAX_NGRAN 2
#define MAX_NSAMP 576

// Counter for counting up
int counter = 0;

// Hello MP3 data (converted from hello.mp3)
// This will be the actual MP3 data from your hello.mp3 file
// Using the generated header file

// Touch event handler - counts up and plays MP3 on any touch
static void touch_event_handler(lv_event_t *e)
{
    counter++;
    Serial.printf("=== Touch detected - Count: %d - Playing Hello MP3 at Max Volume ===\n", counter);
    
    // Update the counter display
    lv_obj_t *counter_label = lv_obj_get_child(lv_screen_active(), 1); // Get the counter label
    char count_text[32];
    snprintf(count_text, sizeof(count_text), "Count: %d", counter);
    lv_label_set_text(counter_label, count_text);
    
    // Play the MP3 using the internal decoder
    play_mp3_at_max_volume((uint8_t*)hello_mp3, hello_mp3_len);
}

bool play_mp3_at_max_volume(uint8_t* src, size_t src_len) {
    Serial.println("Starting MP3 playback at maximum volume...");
    
    int16_t outBuf[MAX_NCHAN * MAX_NGRAN * MAX_NSAMP];
    uint8_t *readPtr = NULL;
    int bytesAvailable = 0, err = 0, offset = 0;
    MP3FrameInfo frameInfo;
    HMP3Decoder decoder = NULL;
    bool codec_begin = false;

    bytesAvailable = src_len;
    readPtr = src;

    decoder = MP3InitDecoder();
    if (decoder == NULL) {
        Serial.println("Could not allocate MP3 decoder");
        return false;
    }
    
    Serial.println("MP3 decoder initialized, starting playback...");
    
    // Turn on audio power at maximum
    instance.powerControl(POWER_SPEAK, true);
    
    do {
        offset = MP3FindSyncWord(readPtr, bytesAvailable);
        if (offset < 0) {
            Serial.println("No MP3 sync word found, ending playback");
            break;
        }
        readPtr += offset;
        bytesAvailable -= offset;
        
        err = MP3Decode(decoder, &readPtr, &bytesAvailable, outBuf, 0);
        if (err) {
            Serial.printf("MP3 Decode ERROR: %d\n", err);
            MP3FreeDecoder(decoder);
            return false;
        } else {
            MP3GetLastFrameInfo(decoder, &frameInfo);
            
            if (!codec_begin) {
                codec_begin = true;
                Serial.printf("MP3 Info: rate:%d bits:%d ch:%d\n", 
                            frameInfo.samprate, frameInfo.bitsPerSample, frameInfo.nChans);
                
                // Configure I2S for MP3 playback
                instance.player.configureTX(frameInfo.samprate, (i2s_data_bit_width_t)16, 
                                          (i2s_slot_mode_t)frameInfo.nChans);
                Serial.println("I2S configured for MP3 playback");
            }

            // Amplify the audio for maximum volume
            size_t bytes_to_write = (frameInfo.bitsPerSample / 8) * frameInfo.outputSamps;
            int16_t* amplified_buffer = (int16_t*)outBuf;
            
            // Apply volume boost (amplify by 4x for maximum volume)
            for (int i = 0; i < frameInfo.outputSamps; i++) {
                int32_t sample = amplified_buffer[i];
                sample = sample * 4; // Amplify by 4x
                if (sample > 32767) sample = 32767; // Clip to prevent distortion
                if (sample < -32768) sample = -32768;
                amplified_buffer[i] = (int16_t)sample;
            }

            // Write amplified audio to I2S
            instance.player.write((uint8_t *)amplified_buffer, bytes_to_write);
        }

    } while (bytesAvailable > 0);

    MP3FreeDecoder(decoder);
    Serial.println("MP3 playback complete");
    return true;
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Hello MP3 Max Volume Demo ===");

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

    // Create simple UI
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "Touch to Count Up");
    lv_obj_align(label1, LV_ALIGN_TOP_MID, 0, 20);
    
    // Create counter display
    lv_obj_t *counter_label = lv_label_create(lv_screen_active());
    lv_label_set_text(counter_label, "Count: 0");
    lv_obj_align(counter_label, LV_ALIGN_CENTER, 0, 0);
    
    // Create a full-screen transparent button to capture any touch
    lv_obj_t *touch_area = lv_button_create(lv_screen_active());
    lv_obj_set_size(touch_area, LV_PCT(100), LV_PCT(100));
    lv_obj_set_pos(touch_area, 0, 0);
    lv_obj_set_style_bg_opa(touch_area, LV_OPA_0, 0); // Make it transparent
    lv_obj_set_style_border_width(touch_area, 0, 0); // No border
    
    // Add touch event handler
    lv_obj_add_event_cb(touch_area, touch_event_handler, LV_EVENT_CLICKED, NULL);
    
    Serial.println("Hello MP3 max volume demo ready - touch anywhere to play!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 