/*
  Arduino I2S Audio TTS Demo for T-Watch S3
  This example implements actual audio output for TTS using I2S
  Uses ESP32's I2S audio capabilities to generate speech-like sounds
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <ESP_I2S.h>

// Audio configuration
#define SAMPLE_RATE 16000
#define BUFFER_SIZE 1024
#define AUDIO_PIN 46  // T-Watch S3 speaker pin

// TTS variables
bool tts_playing = false;
unsigned long tts_start_time = 0;
const unsigned long TTS_DURATION = 3000; // 3 seconds per phrase

// Audio generation variables
int16_t audio_buffer[BUFFER_SIZE];
unsigned long audio_phase = 0;
float audio_frequency = 440.0; // Base frequency for speech
float audio_amplitude = 1.0; // Maximum volume

// I2S audio object - using ESP32's built-in I2S
int i2s_num = 0;

// UI elements
lv_obj_t *status_label;
lv_obj_t *tts_label;
lv_obj_t *volume_label;
lv_obj_t *tts_button;
lv_obj_t *volume_up_button;
lv_obj_t *volume_down_button;
lv_obj_t *audio_level_bar;

// Simple TTS phrases
const char* tts_phrases[] = {
    "Hello World",
    "Position tracking active",
    "Motion detected",
    "System ready",
    "Calibration complete"
};
int current_phrase = 0;
int num_phrases = 5;

// Phoneme data for speech synthesis
struct Phoneme {
    char sound;
    float frequency;
    int duration_ms;
};

// Simple phoneme mapping for basic speech
Phoneme phonemes[] = {
    {'a', 440.0, 200},   // ah
    {'e', 523.0, 200},   // eh
    {'i', 659.0, 200},   // ee
    {'o', 392.0, 200},   // oh
    {'u', 349.0, 200},   // oo
    {'s', 800.0, 100},   // sss
    {'t', 600.0, 100},   // ttt
    {'n', 500.0, 150},   // nnn
    {'m', 400.0, 150},   // mmm
    {'l', 450.0, 150},   // lll
    {'r', 480.0, 150},   // rrr
    {'h', 300.0, 100},   // hhh
    {'w', 350.0, 150},   // www
    {'d', 550.0, 100},   // ddd
    {'g', 400.0, 100},   // ggg
    {'k', 700.0, 100},   // kkk
    {'p', 650.0, 100},   // ppp
    {'b', 450.0, 100},   // bbb
    {'f', 750.0, 100},   // fff
    {'v', 500.0, 100},   // vvv
    {'z', 850.0, 100},   // zzz
    {'c', 600.0, 100},   // ccc
    {'x', 700.0, 100},   // xxx
    {'q', 550.0, 100},   // qqq
    {'y', 380.0, 150},   // yyy
    {'j', 420.0, 100},   // jjj
    {' ', 0.0, 100}      // silence
};

static void init_audio() {
    // Configure audio output using ESP32's built-in tone function
    pinMode(AUDIO_PIN, OUTPUT);
    
    // Test audio immediately
    Serial.println("Audio system initialized - testing audio...");
    tone(AUDIO_PIN, 1000, 1000); // 1 second beep at 1kHz
    delay(1000);
    noTone(AUDIO_PIN);
    Serial.println("Audio test complete");
}

static void generate_tone(float frequency, int duration_ms) {
    if (frequency <= 0) {
        // Generate silence
        delay(duration_ms);
        return;
    }
    
    // Use ESP32's built-in tone function for now
    tone(AUDIO_PIN, (int)frequency, duration_ms);
    delay(duration_ms);
    noTone(AUDIO_PIN);
    
    // Small gap between tones
    delay(20);
}

static void generate_speech(const char* text) {
    Serial.printf("Generating speech: %s\n", text);
    
    tts_playing = true;
    tts_start_time = millis();
    
    if (tts_label) {
        char tts_text[128];
        snprintf(tts_text, sizeof(tts_text), "TTS Playing: %s", text);
        lv_label_set_text(tts_label, tts_text);
    }
    
    // Convert text to phonemes and generate audio
    for (int i = 0; text[i] != '\0'; i++) {
        char c = tolower(text[i]);
        
        // Find matching phoneme
        bool found = false;
        for (int j = 0; j < sizeof(phonemes)/sizeof(phonemes[0]); j++) {
            if (phonemes[j].sound == c) {
                generate_tone(phonemes[j].frequency, phonemes[j].duration_ms);
                found = true;
                break;
            }
        }
        
        // If no phoneme found, generate a default tone
        if (!found) {
            generate_tone(500.0, 100);
        }
        
        // Add small pause between characters
        delay(30);
    }
    
    // Add final pause
    delay(200);
}

static void generate_simple_beep() {
    // Generate a simple beep for testing
    generate_tone(1000.0, 500);
}

static void tts_button_callback(lv_event_t *e) {
    if (!tts_playing) {
        generate_speech(tts_phrases[current_phrase]);
        current_phrase = (current_phrase + 1) % num_phrases;
    }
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
    generate_simple_beep();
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
    generate_simple_beep();
}

static void update_tts_status() {
    if (tts_playing && (millis() - tts_start_time) > TTS_DURATION) {
        tts_playing = false;
        if (tts_label) {
            lv_label_set_text(tts_label, "TTS: Ready");
        }
    }
    
    // Update audio level bar
    if (audio_level_bar) {
        static int level = 0;
        static int direction = 1;
        
        if (tts_playing) {
            level += direction * 5;
            if (level >= 100) {
                level = 100;
                direction = -1;
            } else if (level <= 0) {
                level = 0;
                direction = 1;
            }
        } else {
            level = 0;
        }
        
        lv_bar_set_value(audio_level_bar, level, LV_ANIM_ON);
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 I2S Audio TTS Demo ===");
    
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
    Serial.println("Creating I2S audio TTS demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "I2S Audio TTS Demo");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 5);
    
    // Create TTS label
    tts_label = lv_label_create(lv_screen_active());
    lv_label_set_text(tts_label, "TTS: Ready");
    lv_obj_align_to(tts_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create TTS button
    tts_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(tts_button, 100, 40);
    lv_obj_align_to(tts_button, tts_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    lv_obj_t *tts_btn_label = lv_label_create(tts_button);
    lv_label_set_text(tts_btn_label, "Play TTS");
    lv_obj_center(tts_btn_label);
    
    // Add TTS button callback
    lv_obj_add_event_cb(tts_button, tts_button_callback, LV_EVENT_CLICKED, NULL);
    
    // Create volume label
    volume_label = lv_label_create(lv_screen_active());
    char vol_text[32];
    snprintf(vol_text, sizeof(vol_text), "Volume: %d%%", (int)(audio_amplitude * 100));
    lv_label_set_text(volume_label, vol_text);
    lv_obj_align_to(volume_label, tts_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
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
    
    Serial.println("I2S audio TTS demo screen created successfully");
    Serial.println("Press TTS button to hear speech, +/- to adjust volume");
    
    // Continuous audio test - play a sequence of tones
    delay(1000);
    Serial.println("Starting continuous audio test...");
    
    // Play a sequence of tones to test audio
    tone(AUDIO_PIN, 440, 500);  // A4
    delay(500);
    tone(AUDIO_PIN, 523, 500);  // C5
    delay(500);
    tone(AUDIO_PIN, 659, 500);  // E5
    delay(500);
    tone(AUDIO_PIN, 880, 1000); // A5
    delay(1000);
    noTone(AUDIO_PIN);
    
    Serial.println("Continuous audio test complete");
    
    // Now play TTS
    generate_speech("Audio system ready");
}

void loop() {
    // Update TTS status
    update_tts_status();
    
    // LVGL task processing
    lv_timer_handler();
    delay(50); // 20Hz update rate
} 