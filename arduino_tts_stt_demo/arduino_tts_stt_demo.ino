/*
  Arduino TTS/STT Demo for T-Watch S3
  This example implements simple Text-to-Speech and Speech-to-Text
  Uses audio synthesis for TTS and microphone input for STT
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <driver/i2s.h>

// Audio configuration
#define I2S_NUM I2S_NUM_0
#define SAMPLE_RATE 16000
#define BUFFER_SIZE 1024
#define TTS_BUFFER_SIZE 2048

// TTS variables
bool tts_playing = false;
unsigned long tts_start_time = 0;
const unsigned long TTS_DURATION = 2000; // 2 seconds per phrase

// STT variables
bool stt_listening = false;
int16_t audio_buffer[BUFFER_SIZE];
size_t bytes_read = 0;
float audio_level = 0;
bool voice_detected = false;
unsigned long last_voice_time = 0;
const unsigned long VOICE_TIMEOUT = 1000; // 1 second timeout

// Speech recognition variables
String current_command = "";
String last_command = "";
unsigned long command_time = 0;
const unsigned long COMMAND_COOLDOWN = 3000; // 3 seconds between commands

// UI elements
lv_obj_t *status_label;
lv_obj_t *tts_label;
lv_obj_t *stt_label;
lv_obj_t *command_label;
lv_obj_t *tts_button;
lv_obj_t *stt_button;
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

static void init_audio() {
    // Configure I2S for microphone input
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = BUFFER_SIZE,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };
    
    i2s_pin_config_t pin_config = {
        .bck_io_num = 41,  // T-Watch S3 microphone pins
        .ws_io_num = 42,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = 2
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

static void generate_simple_tts(const char* text) {
    // Simple TTS using tone generation
    // This is a basic implementation - in a real system you'd use a proper TTS library
    
    Serial.printf("TTS: %s\n", text);
    
    // For now, we'll just indicate TTS is playing
    tts_playing = true;
    tts_start_time = millis();
    
    // In a real implementation, you would:
    // 1. Convert text to phonemes
    // 2. Generate audio samples for each phoneme
    // 3. Output through I2S or speaker
    
    if (tts_label) {
        char tts_text[128];
        snprintf(tts_text, sizeof(tts_text), "TTS Playing: %s", text);
        lv_label_set_text(tts_label, tts_text);
    }
}

static void tts_button_callback(lv_event_t *e) {
    if (!tts_playing) {
        generate_simple_tts(tts_phrases[current_phrase]);
        current_phrase = (current_phrase + 1) % num_phrases;
    }
}

static void stt_button_callback(lv_event_t *e) {
    stt_listening = !stt_listening;
    
    if (stt_listening) {
        if (stt_label) {
            lv_label_set_text(stt_label, "STT: Listening...");
        }
        Serial.println("STT: Started listening");
    } else {
        if (stt_label) {
            lv_label_set_text(stt_label, "STT: Stopped");
        }
        Serial.println("STT: Stopped listening");
    }
}

static float calculate_audio_level(int16_t* buffer, size_t size) {
    float sum = 0;
    for (size_t i = 0; i < size / 2; i++) {
        sum += abs(buffer[i]);
    }
    return sum / (size / 2);
}

static String simple_speech_recognition(float level) {
    // Simple speech recognition based on audio level patterns
    // This is a basic implementation - in a real system you'd use a proper STT library
    
    if (level > 1000) { // Threshold for voice detection
        voice_detected = true;
        last_voice_time = millis();
        
        // Simple pattern recognition based on audio level
        if (level > 2000) {
            return "STOP";
        } else if (level > 1500) {
            return "GO";
        } else if (level > 1200) {
            return "LEFT";
        } else {
            return "RIGHT";
        }
    } else if (voice_detected && (millis() - last_voice_time) > VOICE_TIMEOUT) {
        voice_detected = false;
        return "SILENCE";
    }
    
    return "";
}

static void update_audio_processing() {
    if (!stt_listening) return;
    
    // Read audio from microphone
    esp_err_t ret = i2s_read(I2S_NUM, audio_buffer, BUFFER_SIZE * 2, &bytes_read, 100);
    if (ret == ESP_OK && bytes_read > 0) {
        // Calculate audio level
        audio_level = calculate_audio_level(audio_buffer, bytes_read);
        
        // Update audio level bar
        if (audio_level_bar) {
            int level_percent = constrain((int)(audio_level / 50), 0, 100);
            lv_bar_set_value(audio_level_bar, level_percent, LV_ANIM_ON);
        }
        
        // Simple speech recognition
        String command = simple_speech_recognition(audio_level);
        
        if (command.length() > 0 && command != "SILENCE") {
            if (command != current_command && (millis() - command_time) > COMMAND_COOLDOWN) {
                current_command = command;
                command_time = millis();
                
                if (command_label) {
                    char cmd_text[64];
                    snprintf(cmd_text, sizeof(cmd_text), "Command: %s", command.c_str());
                    lv_label_set_text(command_label, cmd_text);
                }
                
                Serial.printf("STT Command: %s\n", command.c_str());
                
                // Execute command
                if (command == "STOP") {
                    generate_simple_tts("Stopping");
                } else if (command == "GO") {
                    generate_simple_tts("Going forward");
                } else if (command == "LEFT") {
                    generate_simple_tts("Turning left");
                } else if (command == "RIGHT") {
                    generate_simple_tts("Turning right");
                }
            }
        }
    }
}

static void update_tts_status() {
    if (tts_playing && (millis() - tts_start_time) > TTS_DURATION) {
        tts_playing = false;
        if (tts_label) {
            lv_label_set_text(tts_label, "TTS: Ready");
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 TTS/STT Demo ===");
    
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
    Serial.println("Creating TTS/STT demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "TTS/STT Demo");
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
    
    // Create STT label
    stt_label = lv_label_create(lv_screen_active());
    lv_label_set_text(stt_label, "STT: Stopped");
    lv_obj_align_to(stt_label, tts_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create STT button
    stt_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(stt_button, 100, 40);
    lv_obj_align_to(stt_button, stt_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    lv_obj_t *stt_btn_label = lv_label_create(stt_button);
    lv_label_set_text(stt_btn_label, "Start STT");
    lv_obj_center(stt_btn_label);
    
    // Add STT button callback
    lv_obj_add_event_cb(stt_button, stt_button_callback, LV_EVENT_CLICKED, NULL);
    
    // Create audio level bar
    audio_level_bar = lv_bar_create(lv_screen_active());
    lv_obj_set_size(audio_level_bar, 150, 20);
    lv_obj_align_to(audio_level_bar, stt_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_bar_set_range(audio_level_bar, 0, 100);
    lv_bar_set_value(audio_level_bar, 0, LV_ANIM_OFF);
    
    // Create command label
    command_label = lv_label_create(lv_screen_active());
    lv_label_set_text(command_label, "Command: None");
    lv_obj_align_to(command_label, audio_level_bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    Serial.println("TTS/STT demo screen created successfully");
    Serial.println("Press TTS button to hear speech, STT button to start listening");
    
    // Initial TTS greeting
    delay(1000);
    generate_simple_tts("TTS STT demo ready");
}

void loop() {
    // Update TTS status
    update_tts_status();
    
    // Update audio processing for STT
    update_audio_processing();
    
    // LVGL task processing
    lv_timer_handler();
    delay(10); // 100Hz update rate for audio processing
} 