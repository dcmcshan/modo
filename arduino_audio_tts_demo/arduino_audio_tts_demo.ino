/*
  Arduino Audio TTS Demo for T-Watch S3
  This example implements actual audio output for TTS
  Uses ESP32's I2S audio capabilities to generate speech-like sounds
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <driver/i2s.h>

// Audio configuration
#define I2S_NUM I2S_NUM_1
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
float audio_amplitude = 0.3;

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
    {' ', 0.0, 100}      // silence
};

static void init_audio() {
    // Configure I2S for audio output
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = BUFFER_SIZE,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = 45,  // T-Watch S3 speaker pins
        .ws_io_num = 47,
        .data_out_num = AUDIO_PIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };
    
    esp_err_t ret = i2s_driver_install(I2S_NUM, &i2s_config, 0, NULL);
    if (ret != ESP_OK) {
        Serial.printf("I2S driver install failed: %s\n", esp_err_to_name(ret));
        return;
    }
    
    ret = i2s_set_pin(I2S_NUM, &pin_config);
    if (ret != ESP_OK) {
        Serial.printf("I2S pin config failed: %s\n", esp_err_to_name(ret));
        return;
    }
    
    Serial.println("Audio system initialized");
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
        
        size_t bytes_written = 0;
        esp_err_t ret = i2s_write(I2S_NUM, audio_buffer, samples_to_generate * 2, &bytes_written, 100);
        if (ret != ESP_OK) {
            Serial.printf("I2S write failed: %s\n", esp_err_to_name(ret));
            break;
        }
        
        audio_phase += samples_to_generate;
    }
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
        for (int j = 0; j < sizeof(phonemes)/sizeof(phonemes[0]); j++) {
            if (phonemes[j].sound == c) {
                generate_tone(phonemes[j].frequency, phonemes[j].duration_ms);
                break;
            }
        }
        
        // Add small pause between characters
        delay(50);
    }
    
    // Add final pause
    delay(200);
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
}

static void volume_down_callback(lv_event_t *e) {
    audio_amplitude = max(0.1, audio_amplitude - 0.1);
    
    if (volume_label) {
        char vol_text[32];
        snprintf(vol_text, sizeof(vol_text), "Volume: %d%%", (int)(audio_amplitude * 100));
        lv_label_set_text(volume_label, vol_text);
    }
    
    Serial.printf("Volume down: %.1f\n", audio_amplitude);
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
    
    Serial.println("=== T-Watch S3 Audio TTS Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Initialize audio system
    Serial.println("Initializing audio system...");
    init_audio();
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating audio TTS demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Audio TTS Demo");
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
    
    Serial.println("Audio TTS demo screen created successfully");
    Serial.println("Press TTS button to hear speech, +/- to adjust volume");
    
    // Initial audio test
    delay(1000);
    generate_speech("Audio TTS ready");
}

void loop() {
    // Update TTS status
    update_tts_status();
    
    // LVGL task processing
    lv_timer_handler();
    delay(50); // 20Hz update rate
} 