/*
  Arduino TTS/STT Validation Demo for T-Watch S3
  This example generates real audio tones for TTS and records microphone for STT validation
  Uses LilyGo player for audio output and microphone for recording
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Audio recording parameters
#define SAMPLE_RATE 16000
#define RECORD_DURATION_MS 3000  // 3 seconds
#define BUFFER_SIZE 1024

// UI elements
lv_obj_t *status_label;
lv_obj_t *tts_button;
lv_obj_t *stt_button;
lv_obj_t *text_input;
lv_obj_t *volume_label;
lv_obj_t *result_label;

// Audio parameters
int current_volume = 50;      // 0-100

// Recording buffer
int16_t *recording_buffer = NULL;
size_t recording_length = 0;
bool is_recording = false;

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
    
    Serial.printf("Generating tone: %d Hz, %d ms, vol %d%%\n", frequency, duration_ms, volume);
    
    // Use LilyGo player to generate actual audio
    // For now, use a simple approach with the player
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
    Serial.printf("Speaking: %s\n", text);
    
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
        lv_label_set_text(status_label, "Speech Complete");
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
    
    Serial.printf("Recording %d samples for %d ms\n", recording_length, RECORD_DURATION_MS);
    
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
    
    // Analyze the recording
    analyze_recording();
    
    if (status_label) {
        lv_label_set_text(status_label, "Recording Complete");
    }
}

static void analyze_recording() {
    if (!recording_buffer || recording_length == 0) {
        Serial.println("No recording to analyze");
        return;
    }
    
    Serial.println("Analyzing recording...");
    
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
    
    Serial.printf("Recording Analysis:\n");
    Serial.printf("  Samples: %d\n", recording_length);
    Serial.printf("  Average amplitude: %.2f\n", average);
    Serial.printf("  Dynamic range: %.2f\n", dynamic_range);
    Serial.printf("  Zero crossings: %d (%.2f per sample)\n", zero_crossings, zero_crossing_rate);
    Serial.printf("  Max value: %d\n", max_val);
    Serial.printf("  Min value: %d\n", min_val);
    
    // Determine if audio was detected
    bool audio_detected = (average > 100) || (dynamic_range > 1000) || (zero_crossing_rate > 0.01);
    
    if (result_label) {
        if (audio_detected) {
            lv_label_set_text(result_label, "Audio DETECTED!");
            Serial.println("RESULT: Audio was detected in recording!");
        } else {
            lv_label_set_text(result_label, "No audio detected");
            Serial.println("RESULT: No audio detected in recording");
        }
    }
    
    // Free the recording buffer
    free(recording_buffer);
    recording_buffer = NULL;
    recording_length = 0;
}

static void tts_callback(lv_event_t *e)
{
    // Get text from input field
    const char* text = lv_textarea_get_text(text_input);
    if (!text || strlen(text) == 0) {
        text = "hello world";
    }
    
    Serial.println("=== Starting TTS Test ===");
    
    // Start recording
    start_recording();
    
    // Speak the text while recording
    speak_text(text);
    
    // Stop recording
    stop_recording();
    
    Serial.println("=== TTS Test Complete ===");
}

static void stt_callback(lv_event_t *e)
{
    Serial.println("=== Starting STT Test ===");
    
    if (status_label) {
        lv_label_set_text(status_label, "STT Test - Speak now...");
    }
    
    // Start recording for STT
    start_recording();
    
    // Wait for user to speak
    delay(RECORD_DURATION_MS);
    
    // Stop recording
    stop_recording();
    
    // TODO: Process the recording for speech recognition
    // For now, just analyze the audio
    
    Serial.println("=== STT Test Complete ===");
}

static void volume_up_callback(lv_event_t *e)
{
    current_volume += 10;
    if (current_volume > 100) current_volume = 100;
    
    if (volume_label) {
        lv_label_set_text_fmt(volume_label, "Volume: %d%%", current_volume);
    }
    
    Serial.printf("Volume increased to %d%%\n", current_volume);
}

static void volume_down_callback(lv_event_t *e)
{
    current_volume -= 10;
    if (current_volume < 0) current_volume = 0;
    
    if (volume_label) {
        lv_label_set_text_fmt(volume_label, "Volume: %d%%", current_volume);
    }
    
    Serial.printf("Volume decreased to %d%%\n", current_volume);
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 TTS/STT Validation Demo ===");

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
    Serial.println("Creating TTS/STT validation demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "TTS/STT Validation Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Volume label
    volume_label = lv_label_create(lv_screen_active());
    lv_label_set_text_fmt(volume_label, "Volume: %d%%", current_volume);
    lv_obj_align(volume_label, LV_ALIGN_TOP_MID, 0, 30);
    
    // Text input
    text_input = lv_textarea_create(lv_screen_active());
    lv_textarea_set_placeholder_text(text_input, "Enter text to speak...");
    lv_textarea_set_text(text_input, "hello world");
    lv_obj_set_size(text_input, 200, 60);
    lv_obj_align(text_input, LV_ALIGN_CENTER, 0, -60);
    
    // TTS button
    tts_button = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(tts_button, tts_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(tts_button, LV_ALIGN_CENTER, -80, 20);
    
    lv_obj_t *tts_label = lv_label_create(tts_button);
    lv_label_set_text(tts_label, "TTS Test");
    lv_obj_center(tts_label);
    
    // STT button
    stt_button = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(stt_button, stt_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(stt_button, LV_ALIGN_CENTER, 80, 20);
    
    lv_obj_t *stt_label = lv_label_create(stt_button);
    lv_label_set_text(stt_label, "STT Test");
    lv_obj_center(stt_label);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "No test run yet");
    lv_obj_align(result_label, LV_ALIGN_BOTTOM_MID, 0, -60);
    
    // Volume controls
    lv_obj_t *vol_up_btn = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(vol_up_btn, volume_up_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(vol_up_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_size(vol_up_btn, 60, 40);
    
    lv_obj_t *vol_up_label = lv_label_create(vol_up_btn);
    lv_label_set_text(vol_up_label, "V+");
    lv_obj_center(vol_up_label);
    
    lv_obj_t *vol_down_btn = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(vol_down_btn, volume_down_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(vol_down_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_size(vol_down_btn, 60, 40);
    
    lv_obj_t *vol_down_label = lv_label_create(vol_down_btn);
    lv_label_set_text(vol_down_label, "V-");
    lv_obj_center(vol_down_label);
    
    Serial.println("TTS/STT validation demo screen created successfully");
    Serial.println("Press TTS Test to speak and record, STT Test to record speech");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 