/*
  Arduino I2S Comprehensive Audio Test for T-Watch S3
  This example uses ESP32's I2S driver directly to generate audio
  Uses the MAX98357A amplifier with correct T-Watch S3 pins
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <driver/i2s_std.h>

// T-Watch S3 MAX98357A amplifier pins
#define I2S_BCLK_PIN (gpio_num_t)48    // Bit Clock
#define I2S_WCLK_PIN (gpio_num_t)15    // Word Clock (LRCLK)
#define I2S_DOUT_PIN (gpio_num_t)46    // Data Out

// I2S configuration
#define SAMPLE_RATE 44100
#define BUFFER_SIZE 1024

// I2S handle
i2s_chan_handle_t rx_handle = NULL;
i2s_chan_handle_t tx_handle = NULL;

// UI elements
lv_obj_t *status_label;
lv_obj_t *test_button;
lv_obj_t *frequency_label;
lv_obj_t *volume_label;

// Audio parameters
int current_frequency = 440;  // A4 note
int current_volume = 50;      // 0-100

static void generate_sine_wave(int frequency, int volume, int duration_ms) {
    if (frequency <= 0) return;
    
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
    esp_err_t ret = i2s_channel_write(tx_handle, buffer, samples * sizeof(int16_t), &bytes_written, portMAX_DELAY);
    
    if (ret != ESP_OK) {
        Serial.printf("I2S write error: %s\n", esp_err_to_name(ret));
    } else {
        Serial.printf("Wrote %d bytes, %d samples\n", bytes_written, samples);
    }
    
    free(buffer);
}

static void test_audio_callback(lv_event_t *e)
{
    Serial.printf("Testing I2S audio with %d Hz at volume %d\n", current_frequency, current_volume);
    
    if (status_label) {
        lv_label_set_text(status_label, "Playing Tone...");
    }
    
    // Generate a 1-second tone
    generate_sine_wave(current_frequency, current_volume, 1000);
    
    if (status_label) {
        lv_label_set_text(status_label, "Tone Complete");
    }
}

static void frequency_up_callback(lv_event_t *e)
{
    current_frequency += 100;
    if (current_frequency > 2000) current_frequency = 2000;
    
    if (frequency_label) {
        lv_label_set_text_fmt(frequency_label, "Freq: %d Hz", current_frequency);
    }
    
    Serial.printf("Frequency increased to %d Hz\n", current_frequency);
}

static void frequency_down_callback(lv_event_t *e)
{
    current_frequency -= 100;
    if (current_frequency < 100) current_frequency = 100;
    
    if (frequency_label) {
        lv_label_set_text_fmt(frequency_label, "Freq: %d Hz", current_frequency);
    }
    
    Serial.printf("Frequency decreased to %d Hz\n", current_frequency);
}

static void volume_up_callback(lv_event_t *e)
{
    current_volume += 10;
    if (current_volume > 100) current_volume = 100;
    
    if (volume_label) {
        lv_label_set_text_fmt(volume_label, "Vol: %d%%", current_volume);
    }
    
    Serial.printf("Volume increased to %d%%\n", current_volume);
}

static void volume_down_callback(lv_event_t *e)
{
    current_volume -= 10;
    if (current_volume < 0) current_volume = 0;
    
    if (volume_label) {
        lv_label_set_text_fmt(volume_label, "Vol: %d%%", current_volume);
    }
    
    Serial.printf("Volume decreased to %d%%\n", current_volume);
}

static bool init_i2s() {
    esp_err_t ret;
    
    // I2S channel configuration
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    ret = i2s_new_channel(&chan_cfg, &tx_handle, &rx_handle);
    if (ret != ESP_OK) {
        Serial.printf("Failed to create I2S channel: %s\n", esp_err_to_name(ret));
        return false;
    }
    
    // I2S standard configuration
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK_PIN,
            .ws = I2S_WCLK_PIN,
            .dout = I2S_DOUT_PIN,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    
    ret = i2s_channel_init_std_mode(tx_handle, &std_cfg);
    if (ret != ESP_OK) {
        Serial.printf("Failed to initialize I2S standard mode: %s\n", esp_err_to_name(ret));
        return false;
    }
    
    ret = i2s_channel_enable(tx_handle);
    if (ret != ESP_OK) {
        Serial.printf("Failed to enable I2S channel: %s\n", esp_err_to_name(ret));
        return false;
    }
    
    Serial.println("I2S initialized successfully");
    return true;
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 I2S Comprehensive Audio Test ===");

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
    Serial.println("Creating I2S audio test screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "I2S Audio Test Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Frequency label
    frequency_label = lv_label_create(lv_screen_active());
    lv_label_set_text_fmt(frequency_label, "Freq: %d Hz", current_frequency);
    lv_obj_align(frequency_label, LV_ALIGN_TOP_MID, 0, 40);
    
    // Volume label
    volume_label = lv_label_create(lv_screen_active());
    lv_label_set_text_fmt(volume_label, "Vol: %d%%", current_volume);
    lv_obj_align(volume_label, LV_ALIGN_TOP_MID, 0, 60);
    
    // Test button
    test_button = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(test_button, test_audio_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(test_button, LV_ALIGN_CENTER, 0, 0);
    
    lv_obj_t *btn_label = lv_label_create(test_button);
    lv_label_set_text(btn_label, "Play Tone");
    lv_obj_center(btn_label);
    
    // Frequency controls
    lv_obj_t *freq_up_btn = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(freq_up_btn, frequency_up_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(freq_up_btn, LV_ALIGN_BOTTOM_LEFT, 20, -20);
    lv_obj_set_size(freq_up_btn, 60, 40);
    
    lv_obj_t *freq_up_label = lv_label_create(freq_up_btn);
    lv_label_set_text(freq_up_label, "F+");
    lv_obj_center(freq_up_label);
    
    lv_obj_t *freq_down_btn = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(freq_down_btn, frequency_down_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(freq_down_btn, LV_ALIGN_BOTTOM_LEFT, 90, -20);
    lv_obj_set_size(freq_down_btn, 60, 40);
    
    lv_obj_t *freq_down_label = lv_label_create(freq_down_btn);
    lv_label_set_text(freq_down_label, "F-");
    lv_obj_center(freq_down_label);
    
    // Volume controls
    lv_obj_t *vol_up_btn = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(vol_up_btn, volume_up_callback, LV_EVENT_CLICKED, NULL);
    lv_obj_align(vol_up_btn, LV_ALIGN_BOTTOM_RIGHT, -90, -20);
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
    
    Serial.println("I2S audio test screen created successfully");
    Serial.println("Press Play Tone to test audio, F+/F- for frequency, V+/V- for volume");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 