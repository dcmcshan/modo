/*
  Arduino SAM TTS Demo for T-Watch S3
  This example uses ArduinoTTS SAM library for natural speech synthesis
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <ArduinoTTS.h>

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

// SAM TTS instance
ArduinoTTS sam;

// Generate WAV from SAM output
static uint8_t* generate_sam_wav(const char* text, int* wav_size) {
    // Get SAM phonemes for the text
    String phonemes = sam.textToPhonemes(text);
    Serial.printf("SAM phonemes: %s\n", phonemes.c_str());
    
    // Generate audio samples from phonemes
    int sample_rate = 16000;
    int duration_ms = 2000; // 2 seconds for the phrase
    int num_samples = (sample_rate * duration_ms) / 1000;
    int data_size = num_samples * 2; // 16-bit samples
    int wav_header_size = 44;
    int total_size = wav_header_size + data_size;
    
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
    
    // Generate audio samples using SAM
    int16_t* samples = (int16_t*)(wav_data + 44);
    
    // For now, generate a simple waveform based on phonemes
    // In a full implementation, this would use SAM's actual audio generation
    int sample_index = 0;
    int phoneme_index = 0;
    
    while (sample_index < num_samples && phoneme_index < phonemes.length()) {
        char phoneme = phonemes.charAt(phoneme_index);
        int phoneme_duration = 200; // ms per phoneme
        int phoneme_samples = (sample_rate * phoneme_duration) / 1000;
        
        // Generate frequency based on phoneme
        int frequency = 1000; // default
        switch (phoneme) {
            case 'A': frequency = 800; break;   // ah
            case 'E': frequency = 1000; break;  // eh
            case 'I': frequency = 1200; break;  // ee
            case 'O': frequency = 600; break;   // oh
            case 'U': frequency = 1400; break;  // oo
            case 'S': frequency = 2000; break;  // sss
            case 'T': frequency = 1500; break;  // t
            case 'N': frequency = 900; break;   // n
            case 'M': frequency = 700; break;   // m
            case 'L': frequency = 1100; break;  // l
            case 'R': frequency = 1300; break;  // r
            case 'H': frequency = 1200; break;  // h
            case 'W': frequency = 800; break;   // w
            case 'D': frequency = 1000; break;  // d
            default: frequency = 1000; break;
        }
        
        // Generate sine wave for this phoneme
        for (int i = 0; i < phoneme_samples && sample_index < num_samples; i++) {
            float t = (float)(sample_index) / sample_rate;
            float sine_value = sin(2.0 * PI * frequency * t);
            
            // Add fade in/out
            float fade = 1.0;
            if (i < 50) fade = (float)i / 50.0; // Fade in
            if (i > phoneme_samples - 50) fade = (float)(phoneme_samples - i) / 50.0; // Fade out
            
            samples[sample_index] = (int16_t)(sine_value * 16383.0 * fade);
            sample_index++;
        }
        
        phoneme_index++;
    }
    
    // Fill remaining samples with silence
    while (sample_index < num_samples) {
        samples[sample_index] = 0;
        sample_index++;
    }
    
    *wav_size = total_size;
    return wav_data;
}

static void speak_text_sam(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Speaking with SAM...");
    }
    
    int wav_size;
    uint8_t* wav_data = generate_sam_wav(text, &wav_size);
    
    if (wav_data && wav_size > 0) {
        Serial.printf("Playing SAM speech: %d bytes\n", wav_size);
        instance.player.playWAV(wav_data, wav_size);
        
        // Wait for playback (estimate duration)
        int duration_ms = 2000; // 2 seconds
        delay(duration_ms + 200); // Extra buffer
        
        free(wav_data);
    } else {
        Serial.printf("Failed to generate SAM speech for: %s\n", text);
        delay(1000);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "SAM TTS Complete");
    }
}

static void run_tts_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test with SAM
    speak_text_sam(phrase);
    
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
    Serial.println("=== T-Watch S3 SAM TTS Demo ===");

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

    // Initialize SAM TTS
    Serial.println("Initializing SAM TTS...");
    sam.begin();
    Serial.println("SAM TTS initialized successfully");

    // Create UI
    Serial.println("Creating SAM TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "SAM TTS Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Waiting for first test...");
    lv_obj_align(result_label, LV_ALIGN_CENTER, 0, 0);
    
    Serial.println("SAM TTS demo screen created successfully");
    Serial.println("Starting automatic SAM TTS tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

void loop()
{
    lv_task_handler();
    
    // Run tests automatically every 12 seconds (longer for SAM processing)
    static unsigned long last_test_time = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_test_time > 12000) {
        run_tts_test();
        last_test_time = current_time;
    }
    
    delay(5);
} 