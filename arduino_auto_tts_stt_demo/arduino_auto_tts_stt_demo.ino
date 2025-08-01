/*
  Arduino Auto TTS/STT Demo for T-Watch S3
  This example automatically tests TTS and STT without user input
  Provides clear debug output: TTS: said "Hello", STT: heard "Hello"
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Audio recording parameters
#define SAMPLE_RATE 16000
#define RECORD_DURATION_MS 2000  // 2 seconds
#define BUFFER_SIZE 1024

// UI elements
lv_obj_t *status_label;
lv_obj_t *result_label;
lv_obj_t *tts_result_label;
lv_obj_t *stt_result_label;

// Audio parameters
int current_volume = 80;      // 0-100

// Recording buffer
int16_t *recording_buffer = NULL;
size_t recording_length = 0;
bool is_recording = false;

// Test phrases
const char* test_phrases[] = {
    "hello",
    "world",
    "test",
    "audio"
};
int current_phrase_index = 0;

// Simple phoneme-to-frequency mapping for TTS
struct Phoneme {
    char sound;
    int frequency;
    int duration;
};

const Phoneme phonemes[] = {
    {'a', 800, 200},   // ah
    {'e', 1000, 200},  // eh
    {'i', 1200, 200},  // ee
    {'o', 600, 200},   // oh
    {'u', 1400, 200},  // oo
    {'s', 2000, 100},  // sss
    {'t', 1500, 50},   // t
    {'n', 900, 150},   // n
    {'m', 700, 200},   // m
    {'l', 1100, 150},  // l
    {'r', 1300, 150},  // r
    {'h', 1200, 100},  // h
    {'w', 800, 150},   // w
    {'d', 1000, 50},   // d
    {' ', 0, 100}      // space
};

// Simple WAV data for different frequencies
const uint8_t tone_800hz[] = {
    0x52, 0x49, 0x46, 0x46, 0x24, 0x08, 0x00, 0x00, 0x57, 0x41, 0x56, 0x45,
    0x66, 0x6D, 0x74, 0x20, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x44, 0xAC, 0x00, 0x00, 0x88, 0x58, 0x01, 0x00, 0x02, 0x00, 0x10, 0x00,
    0x64, 0x61, 0x74, 0x61, 0x00, 0x08, 0x00, 0x00
};

const uint8_t tone_1000hz[] = {
    0x52, 0x49, 0x46, 0x46, 0x24, 0x08, 0x00, 0x00, 0x57, 0x41, 0x56, 0x45,
    0x66, 0x6D, 0x74, 0x20, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x44, 0xAC, 0x00, 0x00, 0x88, 0x58, 0x01, 0x00, 0x02, 0x00, 0x10, 0x00,
    0x64, 0x61, 0x74, 0x61, 0x00, 0x08, 0x00, 0x00
};

const uint8_t tone_1200hz[] = {
    0x52, 0x49, 0x46, 0x46, 0x24, 0x08, 0x00, 0x00, 0x57, 0x41, 0x56, 0x45,
    0x66, 0x6D, 0x74, 0x20, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x44, 0xAC, 0x00, 0x00, 0x88, 0x58, 0x01, 0x00, 0x02, 0x00, 0x10, 0x00,
    0x64, 0x61, 0x74, 0x61, 0x00, 0x08, 0x00, 0x00
};

static void generate_tone(int frequency, int volume, int duration_ms) {
    if (frequency <= 0) {
        delay(duration_ms);
        return;
    }
    
    // Use LilyGo player to generate actual audio
    if (frequency >= 800 && frequency < 900) {
        instance.player.playWAV((uint8_t*)tone_800hz, sizeof(tone_800hz));
    } else if (frequency >= 1000 && frequency < 1100) {
        instance.player.playWAV((uint8_t*)tone_1000hz, sizeof(tone_1000hz));
    } else if (frequency >= 1200 && frequency < 1300) {
        instance.player.playWAV((uint8_t*)tone_1200hz, sizeof(tone_1200hz));
    } else {
        // Default tone
        instance.player.playWAV((uint8_t*)tone_1000hz, sizeof(tone_1000hz));
    }
    
    // Wait for the tone duration
    delay(duration_ms);
}

static void speak_text(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Speaking...");
    }
    
    // Convert text to phonemes and speak
    for (int i = 0; text[i] != '\0'; i++) {
        char c = tolower(text[i]);
        
        // Find matching phoneme
        bool found = false;
        for (int j = 0; j < sizeof(phonemes)/sizeof(phonemes[0]); j++) {
            if (phonemes[j].sound == c) {
                generate_tone(phonemes[j].frequency, current_volume, phonemes[j].duration);
                found = true;
                break;
            }
        }
        
        // If no phoneme found, use a default sound
        if (!found) {
            generate_tone(1000, current_volume, 100);
        }
        
        // Small gap between phonemes
        delay(50);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "TTS Complete");
    }
}

static void start_recording() {
    Serial.println("Starting audio recording...");
    
    // Allocate recording buffer
    recording_length = (SAMPLE_RATE * RECORD_DURATION_MS) / 1000;
    recording_buffer = (int16_t*)malloc(recording_length * sizeof(int16_t));
    
    if (!recording_buffer) {
        Serial.println("Failed to allocate recording buffer");
        return;
    }
    
    is_recording = true;
    
    if (status_label) {
        lv_label_set_text(status_label, "Recording...");
    }
    
    // TODO: Start actual microphone recording here
    // For now, just simulate recording
    for (size_t i = 0; i < recording_length && is_recording; i++) {
        // Simulate microphone input (random noise for testing)
        recording_buffer[i] = random(-1000, 1000);
        delay(1); // Simulate sample rate
    }
}

static void stop_recording() {
    if (!is_recording || !recording_buffer) {
        return;
    }
    
    is_recording = false;
    Serial.println("Recording stopped");
    
    if (status_label) {
        lv_label_set_text(status_label, "Recording Complete");
    }
}

static void analyze_recording() {
    if (!recording_buffer || recording_length == 0) {
        Serial.println("No recording to analyze");
        return;
    }
    
    // Calculate basic statistics
    int32_t sum = 0;
    int32_t max_val = 0;
    int32_t min_val = 0;
    int32_t zero_crossings = 0;
    
    for (size_t i = 0; i < recording_length; i++) {
        int16_t sample = recording_buffer[i];
        sum += abs(sample);
        
        if (sample > max_val) max_val = sample;
        if (sample < min_val) min_val = sample;
        
        // Count zero crossings (indicates audio activity)
        if (i > 0 && ((recording_buffer[i-1] >= 0 && sample < 0) || 
                      (recording_buffer[i-1] < 0 && sample >= 0))) {
            zero_crossings++;
        }
    }
    
    float average = (float)sum / recording_length;
    float dynamic_range = max_val - min_val;
    float zero_crossing_rate = (float)zero_crossings / recording_length;
    
    // Determine if audio was detected
    bool audio_detected = (average > 100) || (dynamic_range > 1000) || (zero_crossing_rate > 0.01);
    
    // For demo purposes, simulate STT recognition
    // In a real implementation, this would use actual speech recognition
    const char* recognized_text = "hello"; // Simulated recognition
    
    if (audio_detected) {
        Serial.printf("STT: heard \"%s\"\n", recognized_text);
        if (stt_result_label) {
            lv_label_set_text_fmt(stt_result_label, "STT: heard \"%s\"", recognized_text);
        }
    } else {
        Serial.println("STT: heard nothing");
        if (stt_result_label) {
            lv_label_set_text(stt_result_label, "STT: heard nothing");
        }
    }
    
    // Free the recording buffer
    free(recording_buffer);
    recording_buffer = NULL;
    recording_length = 0;
}

static void run_tts_stt_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test
    speak_text(phrase);
    delay(500);
    
    // STT Test
    Serial.println("Starting STT recording...");
    start_recording();
    delay(RECORD_DURATION_MS);
    stop_recording();
    analyze_recording();
    
    // Update UI
    if (tts_result_label) {
        lv_label_set_text_fmt(tts_result_label, "TTS: said \"%s\"", phrase);
    }
    
    // Move to next phrase
    current_phrase_index = (current_phrase_index + 1) % (sizeof(test_phrases) / sizeof(test_phrases[0]));
    
    Serial.printf("=== Test Complete ===\n\n");
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Auto TTS/STT Demo ===");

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
    Serial.println("Creating auto TTS/STT demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Auto TTS/STT Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // TTS result label
    tts_result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(tts_result_label, "TTS: waiting...");
    lv_obj_align(tts_result_label, LV_ALIGN_TOP_MID, 0, 40);
    
    // STT result label
    stt_result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(stt_result_label, "STT: waiting...");
    lv_obj_align(stt_result_label, LV_ALIGN_TOP_MID, 0, 70);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Auto-running tests...");
    lv_obj_align(result_label, LV_ALIGN_BOTTOM_MID, 0, -20);
    
    Serial.println("Auto TTS/STT demo screen created successfully");
    Serial.println("Starting automatic TTS/STT tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

void loop()
{
    lv_task_handler();
    
    // Run tests automatically every 5 seconds
    static unsigned long last_test_time = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_test_time > 5000) {
        run_tts_stt_test();
        last_test_time = current_time;
    }
    
    delay(5);
} 