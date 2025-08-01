/*
  Simple Audio Test for T-Watch S3
  Focus on getting actual audio output with volume control
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <ESP_I2S.h>

// Test phrases to try
const char* test_phrases[] = {
    "Hello world",
    "Testing audio",
    "One two three",
    "Audio is working"
};

int current_phrase = 0;

static void event_handler(lv_event_t *e)
{
    Serial.println("=== Audio Test ===");
    
    // Turn up volume to maximum
    Serial.println("Setting volume to maximum...");
    // Note: T-Watch S3 uses player, not codec for volume control
    
    // Generate a simple beep first to test audio system
    Serial.println("Testing with simple beep...");
    generate_test_beep();
    
    delay(1000);
    
    // Now try with a simple tone
    Serial.println("Testing with simple tone...");
    generate_test_tone();
    
    Serial.println("Audio test complete");
}

void generate_test_beep() {
    // Create a simple 1kHz beep for 1 second
    const int sample_rate = 16000;
    const int frequency = 1000; // 1kHz
    const int duration_ms = 1000; // 1 second
    const int num_samples = (sample_rate * duration_ms) / 1000;
    
    // Allocate buffer for audio data
    int16_t* audio_buffer = (int16_t*)malloc(num_samples * 2); // 16-bit samples
    
    if (audio_buffer) {
        // Generate sine wave
        for (int i = 0; i < num_samples; i++) {
            float t = (float)i / sample_rate;
            float sine_value = sin(2.0 * PI * frequency * t);
            audio_buffer[i] = (int16_t)(sine_value * 16383.0); // Scale to 16-bit
        }
        
        // Configure I2S for audio output
        instance.player.configureTX(sample_rate, 16, I2S_SLOT_MODE_MONO);
        
        // Write audio data
        instance.player.write((uint8_t*)audio_buffer, num_samples * 2);
        
        // Free buffer
        free(audio_buffer);
        
        Serial.println("Beep generated and sent to I2S");
    } else {
        Serial.println("Failed to allocate audio buffer");
    }
}

void generate_test_tone() {
    // Create a simple 800Hz tone for 2 seconds
    const int sample_rate = 16000;
    const int frequency = 800; // 800Hz
    const int duration_ms = 2000; // 2 seconds
    const int num_samples = (sample_rate * duration_ms) / 1000;
    
    // Allocate buffer for audio data
    int16_t* audio_buffer = (int16_t*)malloc(num_samples * 2); // 16-bit samples
    
    if (audio_buffer) {
        // Generate sine wave with fade in/out
        for (int i = 0; i < num_samples; i++) {
            float t = (float)i / sample_rate;
            float sine_value = sin(2.0 * PI * frequency * t);
            
            // Add fade in/out
            float fade = 1.0;
            if (i < 100) fade = (float)i / 100.0;
            if (i > num_samples - 100) fade = (float)(num_samples - i) / 100.0;
            
            audio_buffer[i] = (int16_t)(sine_value * 16383.0 * fade);
        }
        
        // Configure I2S for audio output
        instance.player.configureTX(sample_rate, 16, I2S_SLOT_MODE_MONO);
        
        // Write audio data
        instance.player.write((uint8_t*)audio_buffer, num_samples * 2);
        
        // Free buffer
        free(audio_buffer);
        
        Serial.println("Tone generated and sent to I2S");
    } else {
        Serial.println("Failed to allocate audio buffer");
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Simple Audio Test ===");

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

    // Set volume to maximum
    Serial.println("Setting volume to maximum...");
    // Note: T-Watch S3 uses player, not codec for volume control
    Serial.println("Volume control not available on T-Watch S3");

    // Create UI
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "Simple Audio Test");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Test Audio");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("Simple audio test ready - tap the button to test audio!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 