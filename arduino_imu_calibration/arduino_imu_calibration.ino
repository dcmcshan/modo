/*
  Arduino IMU Calibration for T-Watch S3
  This example helps calibrate and fix the accelerometer orientation
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Calibration variables
int16_t accelOffsetX = 0, accelOffsetY = 0, accelOffsetZ = 0;
int16_t accelRawX = 0, accelRawY = 0, accelRawZ = 0;
float accelCalibratedX = 0, accelCalibratedY = 0, accelCalibratedZ = 0;
bool isCalibrated = false;
unsigned long calibrationStart = 0;
const unsigned long CALIBRATION_TIME = 3000; // 3 seconds

// UI elements
lv_obj_t *raw_label;
lv_obj_t *calibrated_label;
lv_obj_t *status_label;
lv_obj_t *instruction_label;

static void calibrate_accelerometer() {
    if (!isCalibrated && (millis() - calibrationStart) < CALIBRATION_TIME) {
        // Collect samples for calibration
        int16_t x, y, z;
        if (instance.sensor.getAccelerometer(x, y, z)) {
            accelOffsetX += x;
            accelOffsetY += y;
            accelOffsetZ += z;
        }
    } else if (!isCalibrated && (millis() - calibrationStart) >= CALIBRATION_TIME) {
        // Calculate average offsets
        accelOffsetX /= 300; // Assuming 100Hz sample rate for 3 seconds
        accelOffsetY /= 300;
        accelOffsetZ /= 300;
        
        // Adjust for gravity (should be around 1000 in one axis when stationary)
        accelOffsetZ -= 1000; // Assuming Z is the gravity axis
        
        isCalibrated = true;
        
        if (status_label) {
            lv_label_set_text(status_label, "Calibration Complete!");
        }
        
        Serial.printf("Calibration complete - Offsets: X=%d, Y=%d, Z=%d\n", 
                     accelOffsetX, accelOffsetY, accelOffsetZ);
    }
}

static void update_accelerometer_display() {
    int16_t x, y, z;
    if (instance.sensor.getAccelerometer(x, y, z)) {
        accelRawX = x;
        accelRawY = y;
        accelRawZ = z;
        
        if (isCalibrated) {
            // Apply calibration offsets
            accelCalibratedX = (x - accelOffsetX) / 1000.0;
            accelCalibratedY = (y - accelOffsetY) / 1000.0;
            accelCalibratedZ = (z - accelOffsetZ) / 1000.0;
        }
        
        // Update raw values display
        if (raw_label) {
            char raw_text[128];
            snprintf(raw_text, sizeof(raw_text), 
                "Raw Values:\nX: %d\nY: %d\nZ: %d", x, y, z);
            lv_label_set_text(raw_label, raw_text);
        }
        
        // Update calibrated values display
        if (calibrated_label) {
            char cal_text[128];
            if (isCalibrated) {
                snprintf(cal_text, sizeof(cal_text), 
                    "Calibrated:\nX: %.3f\nY: %.3f\nZ: %.3f", 
                    accelCalibratedX, accelCalibratedY, accelCalibratedZ);
            } else {
                snprintf(cal_text, sizeof(cal_text), 
                    "Calibrating...\n%.1f seconds left", 
                    (CALIBRATION_TIME - (millis() - calibrationStart)) / 1000.0);
            }
            lv_label_set_text(calibrated_label, cal_text);
        }
        
        // Determine orientation
        if (isCalibrated) {
            float absX = abs(accelCalibratedX);
            float absY = abs(accelCalibratedY);
            float absZ = abs(accelCalibratedZ);
            
            if (absZ > absX && absZ > absY) {
                if (accelCalibratedZ > 0.5) {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Screen UP");
                    }
                } else if (accelCalibratedZ < -0.5) {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Screen DOWN");
                    }
                } else {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Screen LEVEL");
                    }
                }
            } else if (absX > absY) {
                if (accelCalibratedX > 0.5) {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Tilted FORWARD");
                    }
                } else {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Tilted BACKWARD");
                    }
                }
            } else {
                if (accelCalibratedY > 0.5) {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Tilted RIGHT");
                    }
                } else {
                    if (instruction_label) {
                        lv_label_set_text(instruction_label, "Tilted LEFT");
                    }
                }
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 IMU Calibration ===");
    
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
    Serial.println("Creating IMU calibration screen...");
    
    // Create a title label
    lv_obj_t *title_label = lv_label_create(lv_screen_active());
    lv_label_set_text(title_label, "IMU Calibration");
    lv_obj_center(title_label);
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Place watch flat and still");
    lv_obj_align_to(status_label, title_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create raw values label
    raw_label = lv_label_create(lv_screen_active());
    lv_label_set_text(raw_label, "Raw Values:\nX: 0\nY: 0\nZ: 0");
    lv_obj_align_to(raw_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create calibrated values label
    calibrated_label = lv_label_create(lv_screen_active());
    lv_label_set_text(calibrated_label, "Calibrating...");
    lv_obj_align_to(calibrated_label, raw_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    // Create instruction label
    instruction_label = lv_label_create(lv_screen_active());
    lv_label_set_text(instruction_label, "Hold still for calibration");
    lv_obj_align_to(instruction_label, calibrated_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);
    
    Serial.println("IMU calibration screen created successfully");
    Serial.println("Place the watch flat and still for 3 seconds");
    
    calibrationStart = millis();
}

void loop() {
    // Run calibration
    calibrate_accelerometer();
    
    // Update accelerometer display
    update_accelerometer_display();
    
    // LVGL task processing
    lv_timer_handler();
    delay(10);
} 