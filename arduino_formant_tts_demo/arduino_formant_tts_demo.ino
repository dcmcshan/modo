/*
  Arduino Formant TTS Demo for T-Watch S3
  This example uses formant synthesis to generate natural-sounding speech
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

// Formant synthesis parameters
struct Formant {
    float f1;  // First formant frequency
    float f2;  // Second formant frequency
    float f3;  // Third formant frequency
    int duration;  // Duration in ms
};

// Formant data for common phonemes (based on speech synthesis research)
const Formant formants[] = {
    // Vowels
    {'a', 700, 1100, 2400, 200},   // ah
    {'e', 500, 1800, 2500, 200},   // eh
    {'i', 300, 2200, 3000, 200},   // ee
    {'o', 500, 800, 2400, 200},    // oh
    {'u', 300, 600, 2400, 200},    // oo
    
    // Consonants
    {'s', 0, 0, 4000, 150},        // sss (fricative)
    {'t', 0, 0, 0, 50},            // t (stop)
    {'n', 300, 1200, 2400, 150},   // n
    {'m', 300, 900, 2200, 200},    // m
    {'l', 400, 1200, 2400, 150},   // l
    {'r', 400, 1200, 1600, 150},   // r
    {'h', 0, 0, 0, 100},           // h (aspiration)
    {'w', 300, 600, 2200, 150},    // w
    {'d', 0, 0, 0, 50},            // d (stop)
};

// Generate formant-based speech
static uint8_t* generate_formant_wav(const char* text, int* wav_size) {
    const int sample_rate = 16000;
    int total_duration_ms = 0;
    
    // Calculate total duration
    for (int i = 0; text[i] != '\0'; i++) {
        char c = tolower(text[i]);
        for (int j = 0; j < sizeof(formants)/sizeof(formants[0]); j++) {
            if (formants[j].f1 == c) {
                total_duration_ms += formants[j].duration;
                break;
            }
        }
        if (c == ' ') total_duration_ms += 100; // Space
    }
    
    int num_samples = (sample_rate * total_duration_ms) / 1000;
    int data_size = num_samples * 2; // 16-bit samples
    int wav_header_size = 44;
    int total_size = wav_header_size + data_size;
    
    uint8_t* wav_data = (uint8_t*)malloc(total_size);
    if (!wav_data) {
        *wav_size = 0;
        return NULL;
    }
    
    // WAV header
    memcpy(wav_data + 0, "RIFF", 4);
    *(uint32_t*)(wav_data + 4) = total_size - 8;
    memcpy(wav_data + 8, "WAVE", 4);
    
    memcpy(wav_data + 12, "fmt ", 4);
    *(uint32_t*)(wav_data + 16) = 16;
    *(uint16_t*)(wav_data + 20) = 1;
    *(uint16_t*)(wav_data + 22) = 1;
    *(uint32_t*)(wav_data + 24) = sample_rate;
    *(uint32_t*)(wav_data + 28) = sample_rate * 2;
    *(uint16_t*)(wav_data + 32) = 2;
    *(uint16_t*)(wav_data + 34) = 16;
    
    memcpy(wav_data + 36, "data", 4);
    *(uint32_t*)(wav_data + 40) = data_size;
    
    // Generate formant-based audio
    int16_t* samples = (int16_t*)(wav_data + 44);
    int sample_index = 0;
    
    for (int char_index = 0; text[char_index] != '\0'; char_index++) {
        char c = tolower(text[char_index]);
        
        if (c == ' ') {
            // Generate silence for space
            int silence_samples = (sample_rate * 100) / 1000;
            for (int i = 0; i < silence_samples && sample_index < num_samples; i++) {
                samples[sample_index++] = 0;
            }
            continue;
        }
        
        // Find matching formant
        Formant formant = {0, 0, 0, 100}; // Default
        for (int j = 0; j < sizeof(formants)/sizeof(formants[0]); j++) {
            if (formants[j].f1 == c) {
                formant = formants[j];
                break;
            }
        }
        
        int phoneme_samples = (sample_rate * formant.duration) / 1000;
        
        // Generate formant synthesis
        for (int i = 0; i < phoneme_samples && sample_index < num_samples; i++) {
            float t = (float)(sample_index) / sample_rate;
            float sample = 0.0;
            
            // Add formants (resonant frequencies)
            if (formant.f1 > 0) {
                sample += 0.3 * sin(2.0 * PI * formant.f1 * t);
            }
            if (formant.f2 > 0) {
                sample += 0.2 * sin(2.0 * PI * formant.f2 * t);
            }
            if (formant.f3 > 0) {
                sample += 0.1 * sin(2.0 * PI * formant.f3 * t);
            }
            
            // Add fundamental frequency for voiced sounds
            if (formant.f1 > 0) {
                float fundamental = 120.0; // Base frequency
                sample += 0.4 * sin(2.0 * PI * fundamental * t);
            }
            
            // Add noise for fricatives
            if (c == 's' || c == 'h') {
                sample += 0.3 * (random(-1000, 1000) / 1000.0);
            }
            
            // Add fade in/out
            float fade = 1.0;
            if (i < 50) fade = (float)i / 50.0;
            if (i > phoneme_samples - 50) fade = (float)(phoneme_samples - i) / 50.0;
            
            // Clamp and scale
            sample = constrain(sample * fade, -1.0, 1.0);
            samples[sample_index] = (int16_t)(sample * 16383.0);
            sample_index++;
        }
    }
    
    // Fill remaining samples with silence
    while (sample_index < num_samples) {
        samples[sample_index] = 0;
        sample_index++;
    }
    
    *wav_size = total_size;
    return wav_data;
}

static void speak_text_formant(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Generating formant speech...");
    }
    
    int wav_size;
    uint8_t* wav_data = generate_formant_wav(text, &wav_size);
    
    if (wav_data && wav_size > 0) {
        Serial.printf("Playing formant speech: %d bytes\n", wav_size);
        
        if (status_label) {
            lv_label_set_text(status_label, "Playing formant speech...");
        }
        
        instance.player.playWAV(wav_data, wav_size);
        
        // Wait for playback
        int duration_ms = 2000; // Estimate
        delay(duration_ms + 200);
        
        free(wav_data);
    } else {
        Serial.printf("Failed to generate formant speech for: %s\n", text);
        delay(1000);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "Formant TTS Complete");
    }
}

// Special function for common words with better formant synthesis
static void speak_word_formant(const char* word) {
    Serial.printf("TTS: said \"%s\"\n", word);
    
    if (status_label) {
        lv_label_set_text(status_label, "Speaking with formants...");
    }
    
    // Custom formant sequences for better pronunciation
    if (strcmp(word, "hello") == 0) {
        // "hello" - h-eh-l-ow
        speak_text_formant("h");
        delay(50);
        speak_text_formant("e");
        delay(30);
        speak_text_formant("l");
        delay(30);
        speak_text_formant("o");
    }
    else if (strcmp(word, "world") == 0) {
        // "world" - w-er-l-d
        speak_text_formant("w");
        delay(50);
        speak_text_formant("o");
        delay(30);
        speak_text_formant("r");
        delay(30);
        speak_text_formant("l");
        delay(30);
        speak_text_formant("d");
    }
    else if (strcmp(word, "test") == 0) {
        // "test" - t-eh-s-t
        speak_text_formant("t");
        delay(30);
        speak_text_formant("e");
        delay(30);
        speak_text_formant("s");
        delay(30);
        speak_text_formant("t");
    }
    else if (strcmp(word, "audio") == 0) {
        // "audio" - aw-d-ee-ow
        speak_text_formant("a");
        delay(50);
        speak_text_formant("u");
        delay(30);
        speak_text_formant("d");
        delay(30);
        speak_text_formant("i");
        delay(30);
        speak_text_formant("o");
    }
    else {
        // Fallback to character-by-character
        speak_text_formant(word);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "Formant TTS Complete");
    }
}

static void run_tts_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test with formant synthesis
    speak_word_formant(phrase);
    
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
    Serial.println("=== T-Watch S3 Formant TTS Demo ===");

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
    Serial.println("Creating formant TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Formant TTS Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Waiting for first test...");
    lv_obj_align(result_label, LV_ALIGN_CENTER, 0, 0);
    
    Serial.println("Formant TTS demo screen created successfully");
    Serial.println("Starting automatic formant TTS tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

void loop()
{
    lv_task_handler();
    
    // Run tests automatically every 10 seconds
    static unsigned long last_test_time = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_test_time > 10000) {
        run_tts_test();
        last_test_time = current_time;
    }
    
    delay(5);
} 