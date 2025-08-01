/*
  Arduino MAX98357A Audio Demo for T-Watch S3
  This example uses PWM on the MAX98357A data pin to generate audio
  Uses the correct T-Watch S3 audio pin configuration
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// T-Watch S3 MAX98357A amplifier pin
#define MAX98357A_DOUT_PIN 46    // Data Out pin to MAX98357A

// Audio generation variables
float audio_amplitude = 1.0; // Maximum volume
int pwm_channel = 0;
int pwm_freq = 5000; // Base PWM frequency
int pwm_resolution = 8; // 8-bit resolution

// UI elements
lv_obj_t *status_label;
lv_obj_t *test_label;
lv_obj_t *volume_label;
lv_obj_t *test_button;
lv_obj_t *volume_up_button;
lv_obj_t *volume_down_button;
lv_obj_t *audio_level_bar;

static void init_audio() {
    // Configure digital output for audio to MAX98357A
    pinMode(MAX98357A_DOUT_PIN, OUTPUT);
    
    Serial.println("MAX98357A audio system initialized with digital output");
}

static void generate_tone(float frequency, int duration_ms) {
    if (frequency <= 0) {
        // Generate silence
        digitalWrite(MAX98357A_DOUT_PIN, LOW);
        delay(duration_ms);
        return;
    }
    
    // Generate tone using digital output with frequency
    int cycles = (frequency * duration_ms) / 1000;
    int half_period_us = 500000 / frequency; // Microseconds for half period
    
    for (int i = 0; i < cycles; i++) {
        digitalWrite(MAX98357A_DOUT_PIN, HIGH);
        delayMicroseconds(half_period_us);
        digitalWrite(MAX98357A_DOUT_PIN, LOW);
        delayMicroseconds(half_period_us);
    }
    
    // Small gap between tones
    delay(20);
}

static void play_test_sequence() {
    Serial.println("Playing test sequence...");
    
    if (test_label) {
        lv_label_set_text(test_label, "Playing: Test Sequence");
    }
    
    // Play a sequence of tones with different frequencies
    for (int i = 0; i < 4; i++) {
        // Vary the frequency to create different tones
        int freq = 1000 + (i * 500);
        generate_tone(freq, 500);
    }
    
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
    
    // Simulate speech with varying PWM frequencies
    int frequencies[] = {800, 1200, 1600, 1000, 1400, 1800, 600};
    int durations[] = {200, 200, 200, 200, 200, 300, 200};
    
    for (int i = 0; i < 7; i++) {
        generate_tone(frequencies[i], durations[i]);
    }
    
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
    
    Serial.println("=== T-Watch S3 MAX98357A Audio Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Initialize audio system
    Serial.println("Initializing MAX98357A audio system...");
    init_audio();
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating MAX98357A audio demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "MAX98357A Audio Demo");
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
    
    Serial.println("MAX98357A audio demo screen created successfully");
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