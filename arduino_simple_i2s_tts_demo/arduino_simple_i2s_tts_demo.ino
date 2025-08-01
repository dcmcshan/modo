/*
  Arduino Simple I2S TTS Demo for T-Watch S3
  This example uses ESP32's built-in I2S library for audio output
  Includes basic Text-to-Speech functionality
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <driver/i2s.h>

// T-Watch S3 MAX98357A amplifier pins
#define I2S_BCLK_PIN 48    // Bit Clock
#define I2S_WCLK_PIN 15    // Word Clock (LRCLK)
#define I2S_DOUT_PIN 46    // Data Out

// I2S configuration
#define SAMPLE_RATE 44100
#define BUFFER_SIZE 1024

// UI elements
lv_obj_t *status_label;
lv_obj_t *tts_button;
lv_obj_t *text_input;
lv_obj_t *volume_label;

// Audio parameters
int current_volume = 50;      // 0-100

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

static void generate_sine_wave(int frequency, int volume, int duration_ms) {
    if (frequency <= 0) {
        delay(duration_ms);
        return;
    }
    
    int samples = (SAMPLE_RATE * duration_ms) / 1000;
    int16_t *buffer = (int16_t*)malloc(samples * sizeof(int16_t));
    
    if (!buffer) {
        Serial.println("Failed to allocate buffer");
        return;
    }
    
    // Generate sine wave
    for (int i = 0; i < samples; i++) {
        float t = (float)i / SAMPLE_RATE;
        float sine_value = sin(2 * PI * frequency * t);
        int16_t sample = (int16_t)(sine_value * volume * 32767 / 100);
        buffer[i] = sample;
    }
    
    // Write to I2S
    size_t bytes_written = 0;
    esp_err_t ret = i2s_write(I2S_NUM_0, buffer, samples * sizeof(int16_t), &bytes_written, portMAX_DELAY);
    
    if (ret != ESP_OK) {
        Serial.printf("I2S write error: %s\n", esp_err_to_name(ret));
    } else {
        Serial.printf("Wrote %d bytes, %d samples\n", bytes_written, samples);
    }
    
    free(buffer);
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
        for (int j = 0; j < sizeof(phonemes)/sizeof(phonemes[0]); j++) {
            if (phonemes[j].sound == c) {
                generate_sine_wave(phonemes[j].frequency, current_volume, phonemes[j].duration);
                break;
            }
        }
        
        // Small gap between phonemes
        delay(50);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "Speech Complete");
    }
}

static void tts_callback(lv_event_t *e)
{
    // Get text from input field
    const char* text = lv_textarea_get_text(text_input);
    if (text && strlen(text) > 0) {
        speak_text(text);
    } else {
        // Default text if input is empty
        speak_text("hello world");
    }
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

static bool init_i2s() {
    esp_err_t ret;
    
    // I2S configuration
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = BUFFER_SIZE,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };
    
    ret = i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
    if (ret != ESP_OK) {
        Serial.printf("Failed to install I2S driver: %s\n", esp_err_to_name(ret));
        return false;
    }
    
    // I2S pin configuration
    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_BCLK_PIN,
        .ws_io_num = I2S_WCLK_PIN,
        .data_out_num = I2S_DOUT_PIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };
    
    ret = i2s_set_pin(I2S_NUM_0, &pin_config);
    if (ret != ESP_OK) {
        Serial.printf("Failed to set I2S pins: %s\n", esp_err_to_name(ret));
        return false;
    }
    
    Serial.println("I2S initialized successfully");
    return true;
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 Simple I2S TTS Demo ===");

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

    // Initialize I2S
    Serial.println("Initializing I2S...");
    if (!init_i2s()) {
        Serial.println("Failed to initialize I2S!");
        return;
    }

    // Create UI
    Serial.println("Creating I2S TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "I2S TTS Demo Ready");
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
    lv_obj_align(text_input, LV_ALIGN_CENTER, 0, -20);
    
    // TTS button
    tts_button = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(tts_button, tts_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(tts_button, LV_ALIGN_CENTER, 0, 40);
    
    lv_obj_t *btn_label = lv_label_create(tts_button);
    lv_label_set_text(btn_label, "Speak");
    lv_obj_center(btn_label);
    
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
    
    Serial.println("I2S TTS demo screen created successfully");
    Serial.println("Enter text and press Speak to test TTS");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 