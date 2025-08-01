/*
  Arduino Proper WAV Demo for T-Watch S3
  Based on the official LilyGoLib playWAV demo pattern
  This creates a proper WAV with actual audio data
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Generate a proper WAV with sine wave data
static uint8_t* generate_test_wav(size_t* wav_size) {
    const int sample_rate = 16000;
    const int frequency = 800; // 800Hz tone
    const int duration_ms = 1000; // 1 second
    const int num_samples = (sample_rate * duration_ms) / 1000;
    const int data_size = num_samples * 2; // 16-bit samples
    const int wav_header_size = 44;
    const int total_size = wav_header_size + data_size;
    
    uint8_t* wav_data = (uint8_t*)malloc(total_size);
    if (!wav_data) {
        *wav_size = 0;
        return NULL;
    }
    
    // WAV header
    // RIFF header
    memcpy(wav_data + 0, "RIFF", 4);
    *(uint32_t*)(wav_data + 4) = total_size - 8; // File size - 8
    memcpy(wav_data + 8, "WAVE", 4);
    
    // fmt chunk
    memcpy(wav_data + 12, "fmt ", 4);
    *(uint32_t*)(wav_data + 16) = 16; // fmt chunk size
    *(uint16_t*)(wav_data + 20) = 1;  // PCM format
    *(uint16_t*)(wav_data + 22) = 1;  // Mono
    *(uint32_t*)(wav_data + 24) = sample_rate; // Sample rate
    *(uint32_t*)(wav_data + 28) = sample_rate * 2; // Byte rate
    *(uint16_t*)(wav_data + 32) = 2;  // Block align
    *(uint16_t*)(wav_data + 34) = 16; // Bits per sample
    
    // data chunk
    memcpy(wav_data + 36, "data", 4);
    *(uint32_t*)(wav_data + 40) = data_size; // Data size
    
    // Generate sine wave data
    int16_t* samples = (int16_t*)(wav_data + 44);
    for (int i = 0; i < num_samples; i++) {
        float t = (float)i / sample_rate;
        float sine_value = sin(2.0 * PI * frequency * t);
        samples[i] = (int16_t)(sine_value * 16383.0); // Scale to 16-bit
    }
    
    *wav_size = total_size;
    return wav_data;
}

static void event_handler(lv_event_t *e)
{
    Serial.println("Play Proper WAV...");
    
    // Generate a proper WAV with actual audio data
    size_t wav_size;
    uint8_t* wav_data = generate_test_wav(&wav_size);
    
    if (wav_data && wav_size > 0) {
        Serial.printf("Playing WAV: %d bytes\n", wav_size);
        
        // Play the WAV using the same pattern as the official demo
        instance.player.playWAV(wav_data, wav_size);
        
        // Wait for playback
        delay(1500);
        
        // Free the buffer
        free(wav_data);
        
        Serial.println("WAV playback completed");
    } else {
        Serial.println("Failed to generate WAV");
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Proper WAV Demo ===");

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
    lv_label_set_text(label1, "Proper WAV Test");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Play Beep");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("Proper WAV demo ready - tap the button to hear a beep!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 