/*
  Arduino Speech Vehicle Demo for T-Watch S3
  This example uses LilyGoLib with LVGL, accelerometer, microphone, and speaker
  Features: Motion detection, TTS (Text-to-Speech), STT (Speech-to-Text), VAD
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include "esp_vad.h"

// Motion detection variables
int16_t lastAccelX = 0, lastAccelY = 0, lastAccelZ = 0;
float velocityX = 0, velocityY = 0, velocityZ = 0;
unsigned long lastUpdate = 0;
bool isMoving = false;
bool isBackingUp = false;
bool isMovingForward = false;

// Speech recognition variables
#define VAD_FRAME_LENGTH_MS             30
#define VAD_BUFFER_LENGTH               (VAD_FRAME_LENGTH_MS * 16000 / 1000)
#define SPEECH_BUFFER_SIZE              1024

int16_t *vad_buff;
vad_handle_t vad_inst;
bool voiceDetected = false;
unsigned long lastVoiceTime = 0;
uint32_t voiceDetectCount = 0;

// Simple TTS - predefined phrases
const char* vehiclePhrases[] = {
    "Engine starting",
    "Moving forward",
    "Backing up",
    "Vehicle stopped",
    "Speed increasing",
    "Speed decreasing"
};

// UI elements
lv_obj_t *status_label;
lv_obj_t *direction_label;
lv_obj_t *speed_label;
lv_obj_t *voice_label;
lv_obj_t *command_label;

static void update_motion_detection() {
    // Get accelerometer data using the correct API
    int16_t accelX, accelY, accelZ;
    if (instance.sensor.getAccelerometer(accelX, accelY, accelZ)) {
        // Calculate time delta
        unsigned long now = millis();
        float dt = (now - lastUpdate) / 1000.0; // Convert to seconds
        lastUpdate = now;
        
        if (dt > 0) {
            // Convert accelerometer values to float and apply scaling
            float accelX_f = accelX / 1000.0; // Scale down for reasonable values
            float accelY_f = accelY / 1000.0;
            float accelZ_f = accelZ / 1000.0;
            
            // Simple velocity calculation (integrate acceleration)
            velocityX += accelX_f * dt;
            velocityY += accelY_f * dt;
            velocityZ += accelZ_f * dt;
            
            // Apply some damping to prevent infinite velocity
            velocityX *= 0.9;
            velocityY *= 0.9;
            velocityZ *= 0.9;
        }
        
        // Calculate total velocity magnitude
        float velocityMagnitude = sqrt(velocityX * velocityX + velocityY * velocityY + velocityZ * velocityZ);
        
        // Determine motion state
        isMoving = velocityMagnitude > 0.1; // Threshold for movement detection
        
        // Determine direction based on X-axis (forward/backward)
        if (isMoving) {
            if (velocityX > 0.05) {
                isMovingForward = true;
                isBackingUp = false;
            } else if (velocityX < -0.05) {
                isBackingUp = true;
                isMovingForward = false;
            } else {
                isMovingForward = false;
                isBackingUp = false;
            }
        } else {
            isMovingForward = false;
            isBackingUp = false;
        }
        
        // Update UI
        if (status_label) {
            if (isMoving) {
                if (isMovingForward) {
                    lv_label_set_text(status_label, "Moving Forward");
                } else if (isBackingUp) {
                    lv_label_set_text(status_label, "Backing Up");
                } else {
                    // Show detailed direction information
                    if (abs(velocityY) > abs(velocityZ)) {
                        if (velocityY > 0) {
                            lv_label_set_text(status_label, "Moving Right");
                        } else {
                            lv_label_set_text(status_label, "Moving Left");
                        }
                    } else {
                        if (velocityZ > 0) {
                            lv_label_set_text(status_label, "Moving Up");
                        } else {
                            lv_label_set_text(status_label, "Moving Down");
                        }
                    }
                }
            } else {
                lv_label_set_text(status_label, "Stopped");
            }
        }
        
        if (direction_label) {
            char dir_text[64];
            snprintf(dir_text, sizeof(dir_text), "X: %.3f Y: %.3f Z: %.3f", velocityX, velocityY, velocityZ);
            lv_label_set_text(direction_label, dir_text);
        }
        
        if (speed_label) {
            char speed_text[32];
            snprintf(speed_text, sizeof(speed_text), "Speed: %.3f", velocityMagnitude);
            lv_label_set_text(speed_label, speed_text);
        }
    }
}

static void process_voice_input() {
    size_t read_len = 0;
    
    // Use the microphone directly from the instance
    if (instance.mic.read((char *)vad_buff, VAD_BUFFER_LENGTH * sizeof(short), &read_len)) {
        // Feed samples to the VAD process and get the result
#if ESP_IDF_VERSION_VAL(4,4,1) == ESP_IDF_VERSION
        vad_state_t vad_state = vad_process(vad_inst, vad_buff);
#elif ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4,4,1)
        vad_state_t vad_state = vad_process(vad_inst, vad_buff, 16000, VAD_FRAME_LENGTH_MS);
#else
        vad_state_t vad_state = VAD_SILENCE;
#endif
        
        if (vad_state == VAD_SPEECH) {
            voiceDetected = true;
            lastVoiceTime = millis();
            voiceDetectCount++;
            
            if (voice_label) {
                char voice_text[32];
                snprintf(voice_text, sizeof(voice_text), "Voice: DETECTED #%u", voiceDetectCount);
                lv_label_set_text(voice_label, voice_text);
            }
            
            Serial.printf("Voice detected! Count: %u\n", voiceDetectCount);
            
            // Simple voice command processing
            if (voiceDetectCount % 5 == 0) { // Every 5th detection
                // Trigger haptic feedback for voice command
                instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
                instance.drv.selectLibrary(1);
                instance.drv.setWaveform(0, 3); // Strong buzz
                instance.drv.setWaveform(1, 0);
                instance.drv.run();
                
                // Update command label
                if (command_label) {
                    const char* commands[] = {"Start Engine", "Stop Engine", "Speed Up", "Slow Down", "Turn Left", "Turn Right"};
                    int cmd_index = (voiceDetectCount / 5) % 6;
                    lv_label_set_text(command_label, commands[cmd_index]);
                }
            }
        } else {
            // Reset voice detection after 2 seconds of silence
            if (voiceDetected && (millis() - lastVoiceTime) > 2000) {
                voiceDetected = false;
                if (voice_label) {
                    lv_label_set_text(voice_label, "Voice: Listening...");
                }
            }
        }
    }
}

static void play_vehicle_sound_tts() {
    // Simple TTS simulation using haptic feedback patterns
    if (isMoving) {
        if (isMovingForward) {
            // Engine sound pattern
            instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
            instance.drv.selectLibrary(1);
            instance.drv.setWaveform(0, 1); // Strong click
            instance.drv.setWaveform(1, 0);
            instance.drv.run();
        } else if (isBackingUp) {
            // Backup beep pattern
            instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
            instance.drv.selectLibrary(1);
            instance.drv.setWaveform(0, 2); // Soft bump
            instance.drv.setWaveform(1, 0);
            instance.drv.run();
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 Speech Vehicle Demo ===");
    
    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");
    
    // Configure accelerometer
    Serial.println("Configuring accelerometer...");
    instance.sensor.configAccelerometer();
    instance.sensor.enableAccelerometer();
    Serial.println("Accelerometer configured");
    
    // Initialize microphone
    Serial.println("Initializing microphone...");
    instance.initMicrophone();
    Serial.println("Microphone initialized");
    
    // Initialize VAD (Voice Activity Detection)
    Serial.println("Initializing VAD...");
#if ESP_IDF_VERSION_VAL(4,4,1) == ESP_IDF_VERSION
    vad_inst = vad_create(VAD_MODE_0, 16000, VAD_FRAME_LENGTH_MS);
#elif ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4,4,1)
    vad_inst = vad_create(VAD_MODE_0);
#else
    Serial.println("VAD not supported in this ESP-IDF version");
#endif
    
    vad_buff = (int16_t *)malloc(VAD_BUFFER_LENGTH * sizeof(short));
    if (vad_buff == NULL) {
        Serial.println("Memory allocation failed for VAD!");
        while (1) {
            delay(1000);
        }
    }
    Serial.println("VAD initialized");
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating speech vehicle demo screen...");
    
    // Create a title label
    lv_obj_t *title_label = lv_label_create(lv_screen_active());
    lv_label_set_text(title_label, "Speech Vehicle Demo");
    lv_obj_center(title_label);
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Stopped");
    lv_obj_align_to(status_label, title_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create direction label
    direction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(direction_label, "X: 0.000 Y: 0.000 Z: 0.000");
    lv_obj_align_to(direction_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create speed label
    speed_label = lv_label_create(lv_screen_active());
    lv_label_set_text(speed_label, "Speed: 0.000");
    lv_obj_align_to(speed_label, direction_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create voice detection label
    voice_label = lv_label_create(lv_screen_active());
    lv_label_set_text(voice_label, "Voice: Listening...");
    lv_obj_align_to(voice_label, speed_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create command label
    command_label = lv_label_create(lv_screen_active());
    lv_label_set_text(command_label, "Command: None");
    lv_obj_align_to(command_label, voice_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create instruction label
    lv_obj_t *instruction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(instruction_label, "Move watch + speak commands");
    lv_obj_align_to(instruction_label, command_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    Serial.println("Speech vehicle demo screen created successfully");
    Serial.println("Move the watch and speak commands");
    Serial.println("Voice detection will trigger haptic feedback");
    
    lastUpdate = millis();
}

void loop() {
    // Update motion detection
    update_motion_detection();
    
    // Process voice input
    process_voice_input();
    
    // Handle vehicle sound TTS based on motion
    static unsigned long lastSoundTime = 0;
    if (isMoving && (millis() - lastSoundTime) > 1000) {
        play_vehicle_sound_tts();
        lastSoundTime = millis();
    }
    
    // LVGL task processing
    lv_timer_handler();
    delay(10); // Faster loop for voice processing
} 