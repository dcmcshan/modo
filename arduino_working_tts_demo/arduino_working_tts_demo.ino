/*
  Arduino Working TTS Demo for T-Watch S3
  This example uses the LilyGo player with proper WAV data containing actual audio
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// UI elements
lv_obj_t *status_label;
lv_obj_t *result_label;

// Test phrases
const char* test_phrases[] = {
    "hello",
    "world",
    "test",
    "audio"
};
int current_phrase_index = 0;

// Generate a proper WAV with sine wave data
static uint8_t* generate_sine_wav(int frequency, int duration_ms, int* wav_size) {
    const int sample_rate = 16000;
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
    for (int i = 0; i < num_samples; i++) {
        float t = (float)i / sample_rate;
        float sine_value = sin(2.0 * PI * frequency * t);
        int16_t sample = (int16_t)(sine_value * 16383.0); // Scale to 16-bit
        *(int16_t*)(wav_data + 44 + i * 2) = sample;
    }
    
    *wav_size = total_size;
    return wav_data;
}

static void generate_tone(int frequency, int duration_ms) {
    if (frequency <= 0) {
        delay(duration_ms);
        return;
    }
    
    int wav_size;
    uint8_t* wav_data = generate_sine_wav(frequency, duration_ms, &wav_size);
    
    if (wav_data && wav_size > 0) {
        Serial.printf("Playing tone: %d Hz, %d ms\n", frequency, duration_ms);
        instance.player.playWAV(wav_data, wav_size);
        delay(duration_ms + 100); // Wait for playback + buffer
        free(wav_data);
    } else {
        Serial.printf("Failed to generate tone: %d Hz\n", frequency);
        delay(duration_ms);
    }
}

static void speak_text(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Speaking...");
    }
    
    // Simple phoneme-to-frequency mapping
    for (int i = 0; text[i] != '\0'; i++) {
        char c = tolower(text[i]);
        
        switch (c) {
            case 'a': generate_tone(800, 200); break;   // ah
            case 'e': generate_tone(1000, 200); break;  // eh
            case 'i': generate_tone(1200, 200); break;  // ee
            case 'o': generate_tone(600, 200); break;   // oh
            case 'u': generate_tone(1400, 200); break;  // oo
            case 's': generate_tone(2000, 100); break;  // sss
            case 't': generate_tone(1500, 50); break;   // t
            case 'n': generate_tone(900, 150); break;   // n
            case 'm': generate_tone(700, 200); break;   // m
            case 'l': generate_tone(1100, 150); break;  // l
            case 'r': generate_tone(1300, 150); break;  // r
            case 'h': generate_tone(1200, 100); break;  // h
            case 'w': generate_tone(800, 150); break;   // w
            case 'd': generate_tone(1000, 50); break;   // d
            case ' ': delay(100); break;                // space
            default: generate_tone(1000, 100); break;   // default
        }
        
        delay(50); // Gap between phonemes
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "TTS Complete");
    }
}

static void run_tts_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test
    speak_text(phrase);
    
    // Update UI
    if (result_label) {
        lv_label_set_text_fmt(result_label, "Last: \"%s\"", phrase);
    }
    
    // Move to next phrase
    current_phrase_index = (current_phrase_index + 1) % (sizeof(test_phrases) / sizeof(test_phrases[0]));
    
    Serial.printf("=== Test Complete ===\n\n");
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Working TTS Demo ===");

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
    Serial.println("Creating working TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Working TTS Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Waiting for first test...");
    lv_obj_align(result_label, LV_ALIGN_CENTER, 0, 0);
    
    Serial.println("Working TTS demo screen created successfully");
    Serial.println("Starting automatic TTS tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

void loop()
{
    lv_task_handler();
    
    // Run tests automatically every 8 seconds (longer for audio)
    static unsigned long last_test_time = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_test_time > 8000) {
        run_tts_test();
        last_test_time = current_time;
    }
    
    delay(5);
} 