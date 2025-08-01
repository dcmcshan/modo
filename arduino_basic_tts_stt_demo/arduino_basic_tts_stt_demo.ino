/*
  Arduino Basic TTS/STT Demo for T-Watch S3
  This example demonstrates TTS/STT concepts with UI feedback
  Shows how TTS and STT would work in a real implementation
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// TTS variables
bool tts_playing = false;
unsigned long tts_start_time = 0;
const unsigned long TTS_DURATION = 2000; // 2 seconds per phrase

// STT variables
bool stt_listening = false;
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
lv_obj_t *mic_level_bar;
lv_obj_t *tts_progress_bar;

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

static void generate_simple_tts(const char* text) {
    // Simple TTS simulation
    // In a real implementation, this would generate actual speech audio
    
    Serial.printf("TTS: %s\n", text);
    
    tts_playing = true;
    tts_start_time = millis();
    
    if (tts_label) {
        char tts_text[128];
        snprintf(tts_text, sizeof(tts_text), "TTS Playing: %s", text);
        lv_label_set_text(tts_label, tts_text);
    }
    
    // Update progress bar
    if (tts_progress_bar) {
        lv_bar_set_value(tts_progress_bar, 0, LV_ANIM_OFF);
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

static String simple_speech_recognition() {
    // Simple speech recognition simulation
    // In a real implementation, this would process actual microphone data
    
    static unsigned long last_simulation = 0;
    static int simulation_counter = 0;
    
    if (stt_listening && (millis() - last_simulation) > 5000) { // Simulate every 5 seconds
        last_simulation = millis();
        simulation_counter++;
        
        // Simulate different commands
        switch (simulation_counter % 4) {
            case 0: return "STOP";
            case 1: return "GO";
            case 2: return "LEFT";
            case 3: return "RIGHT";
        }
    }
    
    return "";
}

static void update_stt_processing() {
    if (!stt_listening) return;
    
    // Simple speech recognition simulation
    String command = simple_speech_recognition();
    
    if (command.length() > 0) {
        if (command != current_command && (millis() - command_time) > COMMAND_COOLDOWN) {
            current_command = command;
            command_time = millis();
            
            if (command_label) {
                char cmd_text[64];
                snprintf(cmd_text, sizeof(cmd_text), "Command: %s", command.c_str());
                lv_label_set_text(command_label, cmd_text);
            }
            
            Serial.printf("STT Command: %s\n", command.c_str());
            
            // Execute command with TTS feedback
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
    
    // Update microphone level bar (simulated)
    if (mic_level_bar) {
        static int mic_level = 0;
        static int mic_direction = 1;
        
        mic_level += mic_direction * 3;
        if (mic_level >= 100) {
            mic_level = 100;
            mic_direction = -1;
        } else if (mic_level <= 0) {
            mic_level = 0;
            mic_direction = 1;
        }
        
        lv_bar_set_value(mic_level_bar, mic_level, LV_ANIM_ON);
    }
}

static void update_tts_status() {
    if (tts_playing) {
        unsigned long elapsed = millis() - tts_start_time;
        int progress = (elapsed * 100) / TTS_DURATION;
        
        if (tts_progress_bar) {
            lv_bar_set_value(tts_progress_bar, progress, LV_ANIM_ON);
        }
        
        if (elapsed > TTS_DURATION) {
            tts_playing = false;
            if (tts_label) {
                lv_label_set_text(tts_label, "TTS: Ready");
            }
            if (tts_progress_bar) {
                lv_bar_set_value(tts_progress_bar, 0, LV_ANIM_OFF);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 Basic TTS/STT Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating basic TTS/STT demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Basic TTS/STT Demo");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 5);
    
    // Create TTS label
    tts_label = lv_label_create(lv_screen_active());
    lv_label_set_text(tts_label, "TTS: Ready");
    lv_obj_align_to(tts_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create TTS progress bar
    tts_progress_bar = lv_bar_create(lv_screen_active());
    lv_obj_set_size(tts_progress_bar, 150, 15);
    lv_obj_align_to(tts_progress_bar, tts_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    lv_bar_set_range(tts_progress_bar, 0, 100);
    lv_bar_set_value(tts_progress_bar, 0, LV_ANIM_OFF);
    
    // Create TTS button
    tts_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(tts_button, 100, 40);
    lv_obj_align_to(tts_button, tts_progress_bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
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
    
    // Create microphone level bar
    mic_level_bar = lv_bar_create(lv_screen_active());
    lv_obj_set_size(mic_level_bar, 150, 15);
    lv_obj_align_to(mic_level_bar, stt_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_bar_set_range(mic_level_bar, 0, 100);
    lv_bar_set_value(mic_level_bar, 0, LV_ANIM_OFF);
    
    // Create command label
    command_label = lv_label_create(lv_screen_active());
    lv_label_set_text(command_label, "Command: None");
    lv_obj_align_to(command_label, mic_level_bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    Serial.println("Basic TTS/STT demo screen created successfully");
    Serial.println("Press TTS button to simulate speech, STT button to start listening");
    
    // Initial TTS greeting
    delay(1000);
    generate_simple_tts("TTS STT demo ready");
}

void loop() {
    // Update TTS status
    update_tts_status();
    
    // Update STT processing
    update_stt_processing();
    
    // LVGL task processing
    lv_timer_handler();
    delay(50); // 20Hz update rate
} 