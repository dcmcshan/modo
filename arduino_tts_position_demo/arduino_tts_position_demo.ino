/*
  Arduino TTS Position Demo for T-Watch S3
  This example combines position tracking with Text-to-Speech
  Uses ESP32-S3's built-in speech synthesis to announce motion events
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include "esp_tts.h"

// Position tracking variables
float velocityX = 0, velocityY = 0, velocityZ = 0;
float positionX = 0, positionY = 0, positionZ = 0;
float lastAccelX = 0, lastAccelY = 0, lastAccelZ = 0;
unsigned long lastUpdate = 0;
float dt = 0.02; // 50Hz update rate

// Calibration offsets
float offsetX = 0, offsetY = 0, offsetZ = 0;
bool isCalibrated = false;
unsigned long calibrationStart = 0;
const unsigned long CALIBRATION_TIME = 2000; // 2 seconds

// Motion detection
bool isMoving = false;
bool wasMoving = false;
float motionThreshold = 0.05;
float velocityThreshold = 0.01;

// TTS variables
esp_tts_handle_t tts_handle;
bool tts_initialized = false;
unsigned long lastTTSAnnouncement = 0;
const unsigned long TTS_COOLDOWN = 2000; // 2 seconds between announcements

// Direction tracking
String lastDirection = "";
String currentDirection = "";

// UI elements
lv_obj_t *position_label;
lv_obj_t *velocity_label;
lv_obj_t *status_label;
lv_obj_t *tts_label;
lv_obj_t *reset_button;

// Graph for position tracking
lv_obj_t *position_graph;
lv_chart_series_t *posX_series;
lv_chart_series_t *posY_series;
lv_chart_series_t *posZ_series;

static void calibrate_accelerometer() {
    if (!isCalibrated && (millis() - calibrationStart) < CALIBRATION_TIME) {
        // Collect samples for calibration
        int16_t x, y, z;
        if (instance.sensor.getAccelerometer(x, y, z)) {
            offsetX += x / 1000.0;
            offsetY += y / 1000.0;
            offsetZ += z / 1000.0;
        }
    } else if (!isCalibrated && (millis() - calibrationStart) >= CALIBRATION_TIME) {
        // Calculate average offsets
        int samples = CALIBRATION_TIME * 50 / 1000; // 50Hz sample rate
        offsetX /= samples;
        offsetY /= samples;
        offsetZ /= samples;
        
        // Adjust for gravity (should be around 1.0 in one axis when stationary)
        offsetZ -= 1.0; // Assuming Z is the gravity axis
        
        isCalibrated = true;
        
        Serial.printf("Calibration complete - Offsets: X=%.3f, Y=%.3f, Z=%.3f\n", 
                     offsetX, offsetY, offsetZ);
    }
}

static void init_tts() {
    if (!tts_initialized) {
        // Initialize TTS
        esp_tts_config_t tts_config = {
            .sample_rate = 16000,
            .bits_per_sample = 16,
            .channels = 1,
            .buffer_size = 1024,
            .priority = 5,
            .stack_size = 4096,
            .task_core_id = 0
        };
        
        esp_err_t ret = esp_tts_init(&tts_config, &tts_handle);
        if (ret == ESP_OK) {
            tts_initialized = true;
            Serial.println("TTS initialized successfully");
            
            // Test TTS with a simple message
            esp_tts_speak(tts_handle, "Position tracking ready", strlen("Position tracking ready"));
        } else {
            Serial.printf("TTS initialization failed: %s\n", esp_err_to_name(ret));
        }
    }
}

static void reset_position() {
    positionX = 0;
    positionY = 0;
    positionZ = 0;
    velocityX = 0;
    velocityY = 0;
    velocityZ = 0;
    lastAccelX = 0;
    lastAccelY = 0;
    lastAccelZ = 0;
    
    Serial.println("Position reset to origin");
    
    // Announce reset via TTS
    if (tts_initialized) {
        esp_tts_speak(tts_handle, "Position reset", strlen("Position reset"));
    }
}

static void reset_button_callback(lv_event_t *e) {
    reset_position();
}

static String determine_direction(float velX, float velY, float velZ) {
    float absX = abs(velX);
    float absY = abs(velY);
    float absZ = abs(velZ);
    
    if (absX > absY && absX > absZ) {
        if (velX > 0.02) return "forward";
        else if (velX < -0.02) return "backward";
    } else if (absY > absX && absY > absZ) {
        if (velY > 0.02) return "right";
        else if (velY < -0.02) return "left";
    } else if (absZ > absX && absZ > absY) {
        if (velZ > 0.02) return "up";
        else if (velZ < -0.02) return "down";
    }
    
    return "stationary";
}

static void announce_motion(String direction, float speed) {
    if (!tts_initialized || (millis() - lastTTSAnnouncement) < TTS_COOLDOWN) {
        return;
    }
    
    char announcement[128];
    if (direction == "stationary") {
        snprintf(announcement, sizeof(announcement), "Stopped moving");
    } else {
        snprintf(announcement, sizeof(announcement), "Moving %s at speed %.1f", 
                direction.c_str(), speed);
    }
    
    esp_tts_speak(tts_handle, announcement, strlen(announcement));
    lastTTSAnnouncement = millis();
    
    Serial.printf("TTS Announcement: %s\n", announcement);
}

static void update_position_tracking() {
    int16_t x, y, z;
    if (instance.sensor.getAccelerometer(x, y, z)) {
        // Apply calibration and convert to float
        float accelX = x / 1000.0 - offsetX;
        float accelY = y / 1000.0 - offsetY;
        float accelZ = z / 1000.0 - offsetZ;
        
        // Calculate time delta
        unsigned long now = millis();
        dt = (now - lastUpdate) / 1000.0;
        lastUpdate = now;
        
        if (dt > 0 && dt < 0.1) { // Sanity check for dt
            // Apply low-pass filter to reduce noise
            float alpha = 0.8;
            accelX = alpha * accelX + (1 - alpha) * lastAccelX;
            accelY = alpha * accelY + (1 - alpha) * lastAccelY;
            accelZ = alpha * accelZ + (1 - alpha) * lastAccelZ;
            
            // Check if device is moving (simple threshold)
            float accelMagnitude = sqrt(accelX * accelX + accelY * accelY + accelZ * accelZ);
            isMoving = accelMagnitude > motionThreshold;
            
            if (isMoving) {
                // Integrate acceleration to get velocity
                velocityX += accelX * dt;
                velocityY += accelY * dt;
                velocityZ += accelZ * dt;
                
                // Apply velocity damping to prevent drift
                velocityX *= 0.95;
                velocityY *= 0.95;
                velocityZ *= 0.95;
                
                // Only integrate position if velocity is significant
                if (abs(velocityX) > velocityThreshold) {
                    positionX += velocityX * dt;
                }
                if (abs(velocityY) > velocityThreshold) {
                    positionY += velocityY * dt;
                }
                if (abs(velocityZ) > velocityThreshold) {
                    positionZ += velocityZ * dt;
                }
            } else {
                // Apply stronger damping when not moving
                velocityX *= 0.8;
                velocityY *= 0.8;
                velocityZ *= 0.8;
            }
            
            // Store current values for next iteration
            lastAccelX = accelX;
            lastAccelY = accelY;
            lastAccelZ = accelZ;
            
            // Determine current direction
            currentDirection = determine_direction(velocityX, velocityY, velocityZ);
            
            // Check for direction changes and announce via TTS
            if (currentDirection != lastDirection) {
                float speed = sqrt(velocityX * velocityX + velocityY * velocityY + velocityZ * velocityZ);
                announce_motion(currentDirection, speed);
                lastDirection = currentDirection;
            }
            
            // Update UI
            if (position_label) {
                char pos_text[128];
                snprintf(pos_text, sizeof(pos_text), 
                    "Position:\nX: %.3f\nY: %.3f\nZ: %.3f", positionX, positionY, positionZ);
                lv_label_set_text(position_label, pos_text);
            }
            
            if (velocity_label) {
                char vel_text[128];
                snprintf(vel_text, sizeof(vel_text), 
                    "Velocity:\nX: %.3f\nY: %.3f\nZ: %.3f", velocityX, velocityY, velocityZ);
                lv_label_set_text(velocity_label, vel_text);
            }
            
            if (status_label) {
                char status_text[64];
                snprintf(status_text, sizeof(status_text), 
                    "Moving: %s | %s", isMoving ? "YES" : "NO", currentDirection.c_str());
                lv_label_set_text(status_label, status_text);
            }
            
            if (tts_label) {
                char tts_text[64];
                snprintf(tts_text, sizeof(tts_text), 
                    "TTS: %s", tts_initialized ? "Ready" : "Failed");
                lv_label_set_text(tts_label, tts_text);
            }
            
            // Update position graph
            if (posX_series && posY_series && posZ_series) {
                lv_chart_set_next_value(position_graph, posX_series, positionX * 100); // Scale for visibility
                lv_chart_set_next_value(position_graph, posY_series, positionY * 100);
                lv_chart_set_next_value(position_graph, posZ_series, positionZ * 100);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 TTS Position Demo ===");
    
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
    
    // Initialize TTS
    Serial.println("Initializing TTS...");
    init_tts();
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating TTS position demo screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Initializing...");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 5);
    
    // Create TTS status label
    tts_label = lv_label_create(lv_screen_active());
    lv_label_set_text(tts_label, "TTS: Initializing...");
    lv_obj_align_to(tts_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    // Create position graph
    position_graph = lv_chart_create(lv_screen_active());
    lv_obj_set_size(position_graph, 220, 80);
    lv_obj_align_to(position_graph, tts_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Configure chart
    lv_chart_set_point_count(position_graph, 60);
    lv_chart_set_range(position_graph, LV_CHART_AXIS_PRIMARY_Y, -500, 500);
    lv_chart_set_div_line_count(position_graph, 3, 3);
    
    // Create series
    posX_series = lv_chart_add_series(position_graph, lv_color_hex(0xFF0000), LV_CHART_AXIS_PRIMARY_Y); // Red
    posY_series = lv_chart_add_series(position_graph, lv_color_hex(0x00FF00), LV_CHART_AXIS_PRIMARY_Y); // Green
    posZ_series = lv_chart_add_series(position_graph, lv_color_hex(0x0000FF), LV_CHART_AXIS_PRIMARY_Y); // Blue
    
    // Create labels for data display
    velocity_label = lv_label_create(lv_screen_active());
    lv_label_set_text(velocity_label, "Velocity:\nX: 0.000\nY: 0.000\nZ: 0.000");
    lv_obj_align_to(velocity_label, position_graph, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 5);
    
    position_label = lv_label_create(lv_screen_active());
    lv_label_set_text(position_label, "Position:\nX: 0.000\nY: 0.000\nZ: 0.000");
    lv_obj_align_to(position_label, velocity_label, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    
    // Create reset button
    reset_button = lv_btn_create(lv_screen_active());
    lv_obj_set_size(reset_button, 80, 30);
    lv_obj_align_to(reset_button, position_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    lv_obj_t *reset_label = lv_label_create(reset_button);
    lv_label_set_text(reset_label, "Reset");
    lv_obj_center(reset_label);
    
    // Add button callback
    lv_obj_add_event_cb(reset_button, reset_button_callback, LV_EVENT_CLICKED, NULL);
    
    Serial.println("TTS position demo screen created successfully");
    Serial.println("Move the watch to hear TTS announcements");
    
    calibrationStart = millis();
    lastUpdate = millis();
}

void loop() {
    // Run calibration
    calibrate_accelerometer();
    
    // Update position tracking
    update_position_tracking();
    
    // LVGL task processing
    lv_timer_handler();
    delay(20); // 50Hz update rate
} 