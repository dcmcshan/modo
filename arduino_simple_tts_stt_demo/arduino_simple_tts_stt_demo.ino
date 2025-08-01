/*
  Arduino Simple TTS/STT Demo for T-Watch S3
  This example implements simple Text-to-Speech and Speech-to-Text
  Uses haptic feedback for TTS and microphone input for STT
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
lv_obj_t *mic_level_label;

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
    // Simple TTS using haptic feedback patterns
    // Different haptic patterns for different phrases
    
    Serial.printf("TTS: %s\n", text);
    
    tts_playing = true;
    tts_start_time = millis();
    
    // Configure haptic feedback
    instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
    instance.drv.selectLibrary(1);
    
    // Different haptic patterns for different phrases
    if (strstr(text, "Hello")) {
        // Greeting pattern
        instance.drv.setWaveform(0, 1); // Strong click
        instance.drv.setWaveform(1, 0);
    } else if (strstr(text, "Position")) {
        // Position tracking pattern
        instance.drv.setWaveform(0, 2); // Soft bump
        instance.drv.setWaveform(1, 2); // Soft bump
        instance.drv.setWaveform(2, 0);
    } else if (strstr(text, "Motion")) {
        // Motion detected pattern
        instance.drv.setWaveform(0, 3); // Soft fuzz
        instance.drv.setWaveform(1, 3); // Soft fuzz
        instance.drv.setWaveform(2, 0);
    } else if (strstr(text, "System")) {
        // System ready pattern
        instance.drv.setWaveform(0, 4); // Strong buzz
        instance.drv.setWaveform(1, 0);
    } else if (strstr(text, "Calibration")) {
        // Calibration complete pattern
        instance.drv.setWaveform(0, 5); // Sharp tick
        instance.drv.setWaveform(1, 5); // Sharp tick
        instance.drv.setWaveform(2, 0);
    } else {
        // Default pattern
        instance.drv.setWaveform(0, 1); // Strong click
        instance.drv.setWaveform(1, 0);
    }
    
    instance.drv.go();
    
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
        
        // Provide haptic feedback for STT start
        instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
        instance.drv.selectLibrary(1);
        instance.drv.setWaveform(0, 1); // Strong click
        instance.drv.setWaveform(1, 0);
        instance.drv.go();
    } else {
        if (stt_label) {
            lv_label_set_text(stt_label, "STT: Stopped");
        }
        Serial.println("STT: Stopped listening");
        
        // Provide haptic feedback for STT stop
        instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
        instance.drv.selectLibrary(1);
        instance.drv.setWaveform(0, 2); // Soft bump
        instance.drv.setWaveform(1, 0);
        instance.drv.go();
    }
}

static String simple_speech_recognition() {
    // Simple speech recognition using microphone input
    // This is a basic implementation that simulates voice commands
    
    // In a real implementation, you would:
    // 1. Read microphone data
    // 2. Process audio for voice activity detection
    // 3. Use a speech recognition library or API
    
    // For now, we'll simulate voice detection based on time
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
            
            // Provide haptic feedback for command recognition
            instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
            instance.drv.selectLibrary(1);
            instance.drv.setWaveform(0, 3); // Soft fuzz
            instance.drv.setWaveform(1, 0);
            instance.drv.go();
            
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
    
    // Update microphone level display (simulated)
    if (mic_level_label) {
        static int mic_level = 0;
        static int mic_direction = 1;
        
        mic_level += mic_direction * 5;
        if (mic_level >= 100) {
            mic_level = 100;
            mic_direction = -1;
        } else if (mic_level <= 0) {
            mic_level = 0;
            mic_direction = 1;
        }
        
        char mic_text[32];
        snprintf(mic_text, sizeof(mic_text), "Mic Level: %d%%", mic_level);
        lv_label_set_text(mic_level_label, mic_text);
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
    
    Serial.println("=== T-Watch S3 Simple TTS/STT Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Configure haptic feedback
    Serial.println("Configuring haptic feedback...");
    instance.drv.begin(Wire);
    instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
    instance.drv.selectLibrary(1);
    Serial.println("Haptic feedback configured");
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating simple TTS/STT demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Simple TTS/STT Demo");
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
    
    // Create microphone level label
    mic_level_label = lv_label_create(lv_screen_active());
    lv_label_set_text(mic_level_label, "Mic Level: 0%");
    lv_obj_align_to(mic_level_label, stt_button, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create command label
    command_label = lv_label_create(lv_screen_active());
    lv_label_set_text(command_label, "Command: None");
    lv_obj_align_to(command_label, mic_level_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    Serial.println("Simple TTS/STT demo screen created successfully");
    Serial.println("Press TTS button to hear haptic feedback, STT button to start listening");
    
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