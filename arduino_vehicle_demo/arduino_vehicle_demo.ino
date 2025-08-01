/*
  Arduino Vehicle Demo for T-Watch S3
  This example uses LilyGoLib with LVGL and accelerometer
  Detects motion direction and simulates vehicle sounds with haptic feedback
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Motion detection variables
int16_t lastAccelX = 0, lastAccelY = 0, lastAccelZ = 0;
float velocityX = 0, velocityY = 0, velocityZ = 0;
unsigned long lastUpdate = 0;
bool isMoving = false;
bool isBackingUp = false;
bool isMovingForward = false;

// Haptic feedback control
bool motorVibrating = false;
bool backupVibrating = false;
unsigned long lastMotorVibrate = 0;
unsigned long lastBackupVibrate = 0;

// UI elements
lv_obj_t *status_label;
lv_obj_t *direction_label;
lv_obj_t *speed_label;
lv_obj_t *velocity_detail_label;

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
        
        if (velocity_detail_label) {
            char detail_text[128];
            snprintf(detail_text, sizeof(detail_text), 
                "Forward: %.3f\nRight: %.3f\nUp: %.3f", 
                velocityX, velocityY, velocityZ);
            lv_label_set_text(velocity_detail_label, detail_text);
        }
    }
}

static void play_motor_haptic() {
    if (!motorVibrating && (millis() - lastMotorVibrate) > 500) {
        // Trigger haptic feedback for motor sound using DRV2605
        instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
        instance.drv.selectLibrary(1); // Use ERM library
        instance.drv.setWaveform(0, 1); // Strong click
        instance.drv.setWaveform(1, 0); // End waveform
        instance.drv.run();
        
        motorVibrating = true;
        lastMotorVibrate = millis();
        
        Serial.println("Motor haptic feedback");
    }
}

static void play_backup_haptic() {
    if (!backupVibrating && (millis() - lastBackupVibrate) > 400) {
        // Trigger haptic feedback for backup sound (different pattern)
        instance.drv.setMode(SensorDRV2605::MODE_INTTRIG);
        instance.drv.selectLibrary(1); // Use ERM library
        instance.drv.setWaveform(0, 2); // Soft bump
        instance.drv.setWaveform(1, 0); // End waveform
        instance.drv.run();
        
        backupVibrating = true;
        lastBackupVibrate = millis();
        
        Serial.println("Backup haptic feedback");
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 Vehicle Demo ===");
    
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
    Serial.println("Creating vehicle demo screen...");
    
    // Create a title label
    lv_obj_t *title_label = lv_label_create(lv_screen_active());
    lv_label_set_text(title_label, "Vehicle Demo");
    lv_obj_center(title_label);
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Stopped");
    lv_obj_align_to(status_label, title_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create direction label (raw values)
    direction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(direction_label, "X: 0.000 Y: 0.000 Z: 0.000");
    lv_obj_align_to(direction_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create speed label
    speed_label = lv_label_create(lv_screen_active());
    lv_label_set_text(speed_label, "Speed: 0.000");
    lv_obj_align_to(speed_label, direction_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create detailed velocity label
    velocity_detail_label = lv_label_create(lv_screen_active());
    lv_label_set_text(velocity_detail_label, "Forward: 0.000\nRight: 0.000\nUp: 0.000");
    lv_obj_align_to(velocity_detail_label, speed_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create instruction label
    lv_obj_t *instruction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(instruction_label, "Move watch to simulate driving");
    lv_obj_align_to(instruction_label, velocity_detail_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create haptic feedback label
    lv_obj_t *haptic_label = lv_label_create(lv_screen_active());
    lv_label_set_text(haptic_label, "Haptic feedback = sound");
    lv_obj_align_to(haptic_label, instruction_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    Serial.println("Vehicle demo screen created successfully");
    Serial.println("Move the watch to simulate vehicle motion");
    Serial.println("Haptic feedback simulates engine/backup sounds");
    
    lastUpdate = millis();
}

void loop() {
    // Update motion detection
    update_motion_detection();
    
    // Handle haptic feedback based on motion
    if (isMoving) {
        if (isMovingForward) {
            play_motor_haptic();
            backupVibrating = false;
        } else if (isBackingUp) {
            play_backup_haptic();
            motorVibrating = false;
        } else {
            // Sideways motion - stop all feedback
            motorVibrating = false;
            backupVibrating = false;
        }
    } else {
        // Not moving - stop all feedback
        motorVibrating = false;
        backupVibrating = false;
    }
    
    // LVGL task processing
    lv_timer_handler();
    delay(20); // Slightly longer delay for motion detection
} 