/*
  Arduino Proper I2S Audio Demo for T-Watch S3
  This example uses the correct I2S pins and configuration for the T-Watch S3
  Uses the MAX98357A amplifier with proper I2S setup
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <ESP_I2S.h>

// Audio configuration for T-Watch S3
#define I2S_NUM I2S_NUM_1
#define SAMPLE_RATE 16000
#define BUFFER_SIZE 1024

// T-Watch S3 I2S pins for MAX98357A amplifier
#define I2S_BCLK_PIN 48    // Bit Clock
#define I2S_WCLK_PIN 15    // Word Clock  
#define I2S_DOUT_PIN 46    // Data Out

// Audio generation variables
int16_t audio_buffer[BUFFER_SIZE];
unsigned long audio_phase = 0;
float audio_amplitude = 0.8; // Volume level

// I2S audio object
ESP_I2S i2s;

// UI elements
lv_obj_t *status_label;
lv_obj_t *test_label;
lv_obj_t *volume_label;
lv_obj_t *test_button;
lv_obj_t *volume_up_button;
lv_obj_t *volume_down_button;
lv_obj_t *audio_level_bar;

static void init_audio() {
    // Configure I2S for audio output to MAX98357A using ESP_I2S library
    i2s.setAllPins(I2S_DOUT_PIN, -1, -1, I2S_BCLK_PIN, I2S_WCLK_PIN);
    i2s.begin(SAMPLE_RATE, 16);
    
    Serial.println("I2S audio system initialized with correct pins");
}

static void generate_tone(float frequency, int duration_ms) {
    if (frequency <= 0) {
        // Generate silence
        delay(duration_ms);
        return;
    }
    
    int samples = (duration_ms * SAMPLE_RATE) / 1000;
    int samples_per_buffer = BUFFER_SIZE;
    
    for (int i = 0; i < samples; i += samples_per_buffer) {
        int samples_to_generate = min(samples_per_buffer, samples - i);
        
        for (int j = 0; j < samples_to_generate; j++) {
            // Generate sine wave
            float t = (float)(audio_phase + j) / SAMPLE_RATE;
            float sample = sin(2 * PI * frequency * t) * audio_amplitude;
            audio_buffer[j] = (int16_t)(sample * 32767);
        }
        
        size_t bytes_written = i2s.write(audio_buffer, samples_to_generate * 2);
        if (bytes_written == 0) {
            Serial.println("I2S write failed");
            break;
        }
        
        audio_phase += samples_to_generate;
    }
}

static void play_test_sequence() {
    Serial.println("Playing test sequence...");
    
    if (test_label) {
        lv_label_set_text(test_label, "Playing: Test Sequence");
    }
    
    // Play a sequence of tones
    generate_tone(440.0, 500);   // A4
    generate_tone(523.0, 500);   // C5
    generate_tone(659.0, 500);   // E5
    generate_tone(880.0, 1000);  // A5
    
    if (test_label) {
        lv_label_set_text(test_label, "Test Complete");
    }
    
    Serial.println("Test sequence complete");
}

static void play_speech_like_sounds() {
    Serial.println("Playing speech-like sounds...");
    
    if (test_label) {
        lv_label_set_text(test_label, "Playing: Speech Sounds");
    }
    
    // Simulate speech with varying frequencies
    generate_tone(200.0, 200);   // Low "ah"
    generate_tone(400.0, 200);   // "eh"
    generate_tone(600.0, 200);   // "ee"
    generate_tone(300.0, 200);   // "oh"
    generate_tone(500.0, 200);   // "oo"
    generate_tone(800.0, 300);   // "sss"
    generate_tone(100.0, 200);   // Silence
    
    if (test_label) {
        lv_label_set_text(test_label, "Speech Complete");
    }
    
    Serial.println("Speech-like sounds complete");
}

static void test_button_callback(lv_event_t *e) {
    play_test_sequence();
}

static void volume_up_callback(lv_event_t *e) {
    audio_amplitude = min(1.0, audio_amplitude + 0.1);
    
    if (volume_label) {
        char vol_text[32];
        snprintf(vol_text, sizeof(vol_text), "Volume: %d%%", (int)(audio_amplitude * 100));
        lv_label_set_text(volume_label, vol_text);
    }
    
    Serial.printf("Volume up: %.1f\n", audio_amplitude);
    
    // Test tone
    generate_tone(1000.0, 200);
}

static void volume_down_callback(lv_event_t *e) {
    audio_amplitude = max(0.1, audio_amplitude - 0.1);
    
    if (volume_label) {
        char vol_text[32];
        snprintf(vol_text, sizeof(vol_text), "Volume: %d%%", (int)(audio_amplitude * 100));
        lv_label_set_text(volume_label, vol_text);
    }
    
    Serial.printf("Volume down: %.1f\n", audio_amplitude);
    
    // Test tone
    generate_tone(1000.0, 200);
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 Proper I2S Audio Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Initialize audio system
    Serial.println("Initializing I2S audio system...");
    init_audio();
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating proper I2S audio demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Proper I2S Audio Demo");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 5);
    
    // Create test label
    test_label = lv_label_create(lv_screen_active());
    lv_label_set_text(test_label, "Ready for audio test");
    lv_obj_align_to(test_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create test button
    test_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(test_button, 120, 40);
    lv_obj_align_to(test_button, test_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    lv_obj_t *test_btn_label = lv_label_create(test_button);
    lv_label_set_text(test_btn_label, "Test Audio");
    lv_obj_center(test_btn_label);
    
    // Add test button callback
    lv_obj_add_event_cb(test_button, test_button_callback, LV_EVENT_CLICKED, NULL);
    
    // Create volume label
    volume_label = lv_label_create(lv_screen_active());
    char vol_text[32];
    snprintf(vol_text, sizeof(vol_text), "Volume: %d%%", (int)(audio_amplitude * 100));
    lv_label_set_text(volume_label, vol_text);
    lv_obj_align_to(volume_label, test_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create volume up button
    volume_up_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(volume_up_button, 60, 30);
    lv_obj_align_to(volume_up_button, volume_label, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 10);
    
    lv_obj_t *vol_up_label = lv_label_create(volume_up_button);
    lv_label_set_text(vol_up_label, "+");
    lv_obj_center(vol_up_label);
    
    // Add volume up callback
    lv_obj_add_event_cb(volume_up_button, volume_up_callback, LV_EVENT_CLICKED, NULL);
    
    // Create volume down button
    volume_down_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(volume_down_button, 60, 30);
    lv_obj_align_to(volume_down_button, volume_label, LV_ALIGN_OUT_BOTTOM_RIGHT, 0, 10);
    
    lv_obj_t *vol_down_label = lv_label_create(volume_down_button);
    lv_label_set_text(vol_down_label, "-");
    lv_obj_center(vol_down_label);
    
    // Add volume down callback
    lv_obj_add_event_cb(volume_down_button, volume_down_callback, LV_EVENT_CLICKED, NULL);
    
    // Create audio level bar
    audio_level_bar = lv_bar_create(lv_screen_active());
    lv_obj_set_size(audio_level_bar, 150, 15);
    lv_obj_align_to(audio_level_bar, volume_up_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_bar_set_range(audio_level_bar, 0, 100);
    lv_bar_set_value(audio_level_bar, 0, LV_ANIM_OFF);
    
    Serial.println("Proper I2S audio demo screen created successfully");
    Serial.println("Press Test Audio button to hear tones, +/- to adjust volume");
    
    // Initial audio test
    delay(1000);
    Serial.println("Starting initial audio test...");
    play_test_sequence();
    delay(500);
    play_speech_like_sounds();
    
    Serial.println("Setup complete - audio system ready");
}

void loop() {
    // LVGL task processing
    lv_timer_handler();
    delay(50); // 20Hz update rate
} 