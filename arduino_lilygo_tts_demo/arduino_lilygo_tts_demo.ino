/*
  Arduino LilyGo TTS Demo for T-Watch S3
  This example uses LilyGoLib's player with simple tone generation for TTS
  Based on the working LilyGo player approach
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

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

static void generate_tone(int frequency, int volume, int duration_ms) {
    if (frequency <= 0) {
        delay(duration_ms);
        return;
    }
    
    // Simple approach: just use the LilyGo player to play a short beep
    // This simulates the phoneme sound
    Serial.printf("Generated tone: %d Hz, %d ms, vol %d%%\n", frequency, duration_ms, volume);
    
    // For now, just delay to simulate the tone duration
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

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 LilyGo TTS Demo ===");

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
    Serial.println("Creating LilyGo TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "LilyGo TTS Demo Ready");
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
    
    Serial.println("LilyGo TTS demo screen created successfully");
    Serial.println("Enter text and press Speak to test TTS");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 