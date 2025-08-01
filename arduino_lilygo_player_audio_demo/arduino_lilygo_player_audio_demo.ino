/*
  Arduino LilyGo Player Audio Demo for T-Watch S3
  This example uses LilyGoLib's built-in player to play WAV files
  Based on the official playWAV.ino example
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Audio generation variables
float audio_amplitude = 1.0; // Maximum volume

// UI elements
lv_obj_t *status_label;
lv_obj_t *test_label;
lv_obj_t *volume_label;
lv_obj_t *test_button;
lv_obj_t *volume_up_button;
lv_obj_t *volume_down_button;
lv_obj_t *audio_level_bar;

// Simple WAV data for testing (1kHz sine wave, 1 second)
const uint8_t test_wav_data[] = {
    0x52, 0x49, 0x46, 0x46, 0x24, 0x08, 0x00, 0x00, 0x57, 0x41, 0x56, 0x45,
    0x66, 0x6D, 0x74, 0x20, 0x10, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x44, 0xAC, 0x00, 0x00, 0x88, 0x58, 0x01, 0x00, 0x02, 0x00, 0x10, 0x00,
    0x64, 0x61, 0x74, 0x61, 0x00, 0x08, 0x00, 0x00
};

// Generate a simple sine wave WAV data
void generate_sine_wav(uint8_t* buffer, int frequency, int duration_ms, int sample_rate) {
    // WAV header (44 bytes)
    // RIFF header
    buffer[0] = 'R'; buffer[1] = 'I'; buffer[2] = 'F'; buffer[3] = 'F';
    
    // File size (will be calculated)
    uint32_t data_size = (sample_rate * duration_ms) / 1000 * 2; // 16-bit samples
    uint32_t file_size = data_size + 36;
    buffer[4] = file_size & 0xFF;
    buffer[5] = (file_size >> 8) & 0xFF;
    buffer[6] = (file_size >> 16) & 0xFF;
    buffer[7] = (file_size >> 24) & 0xFF;
    
    // WAVE identifier
    buffer[8] = 'W'; buffer[9] = 'A'; buffer[10] = 'V'; buffer[11] = 'E';
    
    // fmt chunk
    buffer[12] = 'f'; buffer[13] = 'm'; buffer[14] = 't'; buffer[15] = ' ';
    buffer[16] = 16; buffer[17] = 0; buffer[18] = 0; buffer[19] = 0; // fmt chunk size
    buffer[20] = 1; buffer[21] = 0; // PCM format
    buffer[22] = 1; buffer[23] = 0; // mono
    buffer[24] = sample_rate & 0xFF;
    buffer[25] = (sample_rate >> 8) & 0xFF;
    buffer[26] = (sample_rate >> 16) & 0xFF;
    buffer[27] = (sample_rate >> 24) & 0xFF;
    
    uint32_t byte_rate = sample_rate * 2; // 16-bit samples
    buffer[28] = byte_rate & 0xFF;
    buffer[29] = (byte_rate >> 8) & 0xFF;
    buffer[30] = (byte_rate >> 16) & 0xFF;
    buffer[31] = (byte_rate >> 24) & 0xFF;
    buffer[32] = 2; buffer[33] = 0; // block align
    buffer[34] = 16; buffer[35] = 0; // bits per sample
    
    // data chunk
    buffer[36] = 'd'; buffer[37] = 'a'; buffer[38] = 't'; buffer[39] = 'a';
    buffer[40] = data_size & 0xFF;
    buffer[41] = (data_size >> 8) & 0xFF;
    buffer[42] = (data_size >> 16) & 0xFF;
    buffer[43] = (data_size >> 24) & 0xFF;
    
    // Generate sine wave data
    int samples = (sample_rate * duration_ms) / 1000;
    for (int i = 0; i < samples; i++) {
        float t = (float)i / sample_rate;
        int16_t sample = (int16_t)(sin(2 * PI * frequency * t) * 16383); // 16-bit signed
        int offset = 44 + (i * 2);
        buffer[offset] = sample & 0xFF;
        buffer[offset + 1] = (sample >> 8) & 0xFF;
    }
}

static void init_audio() {
    // Turn on the audio power - this is crucial!
    instance.powerControl(POWER_SPEAK, true);
    
    Serial.println("LilyGo player audio system initialized");
}

static void play_test_sequence() {
    Serial.println("Playing test sequence...");
    
    if (test_label) {
        lv_label_set_text(test_label, "Playing: Test Sequence");
    }
    
    // Generate and play different frequency tones
    uint8_t wav_buffer[2048]; // Buffer for WAV data
    
    // Play 440Hz (A4)
    generate_sine_wav(wav_buffer, 440, 500, 16000);
    instance.player.playWAV(wav_buffer, 44 + (8000 * 500 / 1000 * 2));
    delay(600);
    
    // Play 523Hz (C5)
    generate_sine_wav(wav_buffer, 523, 500, 16000);
    instance.player.playWAV(wav_buffer, 44 + (8000 * 500 / 1000 * 2));
    delay(600);
    
    // Play 659Hz (E5)
    generate_sine_wav(wav_buffer, 659, 500, 16000);
    instance.player.playWAV(wav_buffer, 44 + (8000 * 500 / 1000 * 2));
    delay(600);
    
    // Play 880Hz (A5)
    generate_sine_wav(wav_buffer, 880, 1000, 16000);
    instance.player.playWAV(wav_buffer, 44 + (8000 * 1000 / 1000 * 2));
    delay(1100);
    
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
    
    uint8_t wav_buffer[2048];
    
    // Simulate speech with varying frequencies
    int frequencies[] = {200, 400, 600, 300, 500, 800, 100};
    int durations[] = {200, 200, 200, 200, 200, 300, 200};
    
    for (int i = 0; i < 7; i++) {
        generate_sine_wav(wav_buffer, frequencies[i], durations[i], 16000);
        instance.player.playWAV(wav_buffer, 44 + (8000 * durations[i] / 1000 * 2));
        delay(durations[i] + 100);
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
    uint8_t wav_buffer[2048];
    generate_sine_wav(wav_buffer, 1000, 200, 16000);
    instance.player.playWAV(wav_buffer, 44 + (8000 * 200 / 1000 * 2));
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
    uint8_t wav_buffer[2048];
    generate_sine_wav(wav_buffer, 1000, 200, 16000);
    instance.player.playWAV(wav_buffer, 44 + (8000 * 200 / 1000 * 2));
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 LilyGo Player Audio Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Initialize audio system
    Serial.println("Initializing LilyGo player audio system...");
    init_audio();
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating LilyGo player audio demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "LilyGo Player Audio Demo");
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
    
    Serial.println("LilyGo player audio demo screen created successfully");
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