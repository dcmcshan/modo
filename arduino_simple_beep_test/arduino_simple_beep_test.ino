/*
  Simple Beep Test for T-Watch S3
  Uses the proven working pattern from hello.wav demo
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Simple beep WAV data (1kHz sine wave, 1 second, 16-bit mono, 16kHz)
const uint8_t beep_wav[] = {
    0x52, 0x49, 0x46, 0x46, 0x24, 0x08, 0x00, 0x00, 0x57, 0x41, 0x56, 0x45,
    0x66, 0x6D, 0x74, 0x20, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x40, 0x1F, 0x00, 0x00, 0x80, 0x3E, 0x00, 0x00, 0x02, 0x00, 0x10, 0x00,
    0x64, 0x61, 0x74, 0x61, 0x00, 0x08, 0x00, 0x00
};

// Generate some actual audio data (1kHz sine wave)
const int beep_samples = 16000; // 1 second at 16kHz
int16_t beep_audio[beep_samples];

static void event_handler(lv_event_t *e)
{
    Serial.println("=== Simple Beep Test ===");
    
    // Generate a 1kHz sine wave
    Serial.println("Generating 1kHz sine wave...");
    for (int i = 0; i < beep_samples; i++) {
        float t = (float)i / 16000.0;
        float sine_value = sin(2.0 * PI * 1000.0 * t);
        beep_audio[i] = (int16_t)(sine_value * 16383.0);
    }
    
    // Create a proper WAV header
    uint8_t* wav_data = (uint8_t*)malloc(44 + beep_samples * 2);
    if (wav_data) {
        // Copy WAV header
        memcpy(wav_data, beep_wav, 44);
        
        // Update data size in header
        uint32_t data_size = beep_samples * 2;
        wav_data[40] = data_size & 0xFF;
        wav_data[41] = (data_size >> 8) & 0xFF;
        wav_data[42] = (data_size >> 16) & 0xFF;
        wav_data[43] = (data_size >> 24) & 0xFF;
        
        // Copy audio data
        memcpy(wav_data + 44, beep_audio, beep_samples * 2);
        
        // Play using the proven working pattern
        Serial.println("Playing beep using LilyGo player...");
        instance.player.playWAV(wav_data, 44 + beep_samples * 2);
        
        free(wav_data);
        Serial.println("Beep test complete");
    } else {
        Serial.println("Failed to allocate memory for WAV data");
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Simple Beep Test ===");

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

    // Create UI
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "Simple Beep Test");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Test Beep");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("Simple beep test ready - tap the button to test audio!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 