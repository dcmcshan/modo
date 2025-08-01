/*
  Arduino Comprehensive Vehicle Demo for T-Watch S3
  This example uses LilyGoLib with LVGL and accelerometer
  Features: Detailed motion detection for all 6 directions (up, down, left, right, forward, backward)
  Plus haptic feedback and visual indicators
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Motion detection variables
int16_t lastAccelX = 0, lastAccelY = 0, lastAccelZ = 0;
float velocityX = 0, velocityY = 0, velocityZ = 0;
unsigned long lastUpdate = 0;
bool isMoving = false;

// Direction states
bool isMovingForward = false;
bool isMovingBackward = false;
bool isMovingLeft = false;
bool isMovingRight = false;
bool isMovingUp = false;
bool isMovingDown = false;

// Haptic feedback control
bool hapticActive = false;
unsigned long lastHapticTime = 0;

// UI elements
lv_obj_t *status_label;
lv_obj_t *velocity_label;
lv_obj_t *direction_label;
lv_obj_t *speed_label;
lv_obj_t *haptic_label;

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
        
        // Determine all six directions
        isMovingForward = velocityX > 0.05;
        isMovingBackward = velocityX < -0.05;
        isMovingRight = velocityY > 0.05;
        isMovingLeft = velocityY < -0.05;
        isMovingUp = velocityZ > 0.05;
        isMovingDown = velocityZ < -0.05;
        
        // Update UI
        if (status_label) {
            if (isMoving) {
                // Determine primary direction
                float maxVel = max(max(abs(velocityX), abs(velocityY)), abs(velocityZ));
                if (abs(velocityX) == maxVel) {
                    if (velocityX > 0) {
                        lv_label_set_text(status_label, "FORWARD");
                    } else {
                        lv_label_set_text(status_label, "BACKWARD");
                    }
                } else if (abs(velocityY) == maxVel) {
                    if (velocityY > 0) {
                        lv_label_set_text(status_label, "RIGHT");
                    } else {
                        lv_label_set_text(status_label, "LEFT");
                    }
                } else {
                    if (velocityZ > 0) {
                        lv_label_set_text(status_label, "UP");
                    } else {
                        lv_label_set_text(status_label, "DOWN");
                    }
                }
            } else {
                lv_label_set_text(status_label, "STOPPED");
            }
        }
        
        if (velocity_label) {
            char vel_text[128];
            snprintf(vel_text, sizeof(vel_text), 
                "Forward: %.3f\nBackward: %.3f\nRight: %.3f\nLeft: %.3f\nUp: %.3f\nDown: %.3f", 
                max(0.0f, velocityX), max(0.0f, -velocityX), 
                max(0.0f, velocityY), max(0.0f, -velocityY),
                max(0.0f, velocityZ), max(0.0f, -velocityZ));
            lv_label_set_text(velocity_label, vel_text);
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
        
        // Haptic feedback based on motion
        if (isMoving && !hapticActive && (millis() - lastHapticTime) > 500) {
            // Different haptic patterns for different directions
            if (isMovingForward) {
                // Engine sound pattern
                instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
                instance.drv.selectLibrary(1);
                instance.drv.setWaveform(0, 1); // Strong click
                instance.drv.setWaveform(1, 0);
                instance.drv.run();
            } else if (isMovingBackward) {
                // Backup beep pattern
                instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
                instance.drv.selectLibrary(1);
                instance.drv.setWaveform(0, 2); // Soft bump
                instance.drv.setWaveform(1, 0);
                instance.drv.run();
            } else if (isMovingLeft || isMovingRight) {
                // Turn signal pattern
                instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
                instance.drv.selectLibrary(1);
                instance.drv.setWaveform(0, 4); // Double click
                instance.drv.setWaveform(1, 0);
                instance.drv.run();
            } else if (isMovingUp || isMovingDown) {
                // Elevation change pattern
                instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
                instance.drv.selectLibrary(1);
                instance.drv.setWaveform(0, 3); // Strong buzz
                instance.drv.setWaveform(1, 0);
                instance.drv.run();
            }
            
            hapticActive = true;
            lastHapticTime = millis();
            
            if (haptic_label) {
                lv_label_set_text(haptic_label, "Haptic: ACTIVE");
            }
            
            Serial.printf("Haptic feedback - Direction: %s\n", 
                isMovingForward ? "Forward" : 
                isMovingBackward ? "Backward" : 
                isMovingRight ? "Right" : 
                isMovingLeft ? "Left" : 
                isMovingUp ? "Up" : "Down");
        } else if (!isMoving && hapticActive) {
            hapticActive = false;
            if (haptic_label) {
                lv_label_set_text(haptic_label, "Haptic: INACTIVE");
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 Comprehensive Vehicle Demo ===");
    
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
    
    // Set brightness to maximum
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Create the main screen
    Serial.println("Creating comprehensive vehicle demo screen...");
    
    // Create a title label
    lv_obj_t *title_label = lv_label_create(lv_screen_active());
    lv_label_set_text(title_label, "Vehicle Motion Demo");
    lv_obj_center(title_label);
    
    // Create status label (primary direction)
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "STOPPED");
    lv_obj_align_to(status_label, title_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create velocity breakdown label
    velocity_label = lv_label_create(lv_screen_active());
    lv_label_set_text(velocity_label, "Forward: 0.000\nBackward: 0.000\nRight: 0.000\nLeft: 0.000\nUp: 0.000\nDown: 0.000");
    lv_obj_align_to(velocity_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create raw direction label
    direction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(direction_label, "X: 0.000 Y: 0.000 Z: 0.000");
    lv_obj_align_to(direction_label, velocity_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create speed label
    speed_label = lv_label_create(lv_screen_active());
    lv_label_set_text(speed_label, "Speed: 0.000");
    lv_obj_align_to(speed_label, direction_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create haptic status label
    haptic_label = lv_label_create(lv_screen_active());
    lv_label_set_text(haptic_label, "Haptic: INACTIVE");
    lv_obj_align_to(haptic_label, speed_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create instruction label
    lv_obj_t *instruction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(instruction_label, "Move watch in any direction");
    lv_obj_align_to(instruction_label, haptic_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    Serial.println("Comprehensive vehicle demo screen created successfully");
    Serial.println("Move the watch in any direction to see detailed velocity breakdown");
    Serial.println("Haptic feedback will indicate motion direction");
    
    lastUpdate = millis();
}

void loop() {
    // Update motion detection
    update_motion_detection();
    
    // LVGL task processing
    lv_timer_handler();
    delay(20); // Slightly longer delay for motion detection
} 