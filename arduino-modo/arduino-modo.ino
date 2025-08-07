/**
 * @file      arduino-modo.ino
 * @author    Modo Project
 * @license   MIT
 * @copyright Copyright (c) 2025 Modo Project
 * @date      2025-01-23
 * @brief     IMU-Controlled Eyes with Eyelids for T-Watch S3
 */

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <math.h>

// Eye objects for animation
static lv_obj_t *left_eye;
static lv_obj_t *right_eye;
static lv_obj_t *left_iris;
static lv_obj_t *right_iris;
static lv_obj_t *left_pupil;
static lv_obj_t *right_pupil;

// Eyelid objects
static lv_obj_t *left_upper_eyelid;
static lv_obj_t *right_upper_eyelid;
static lv_obj_t *left_lower_eyelid;
static lv_obj_t *right_lower_eyelid;

// Display labels
static lv_obj_t *accel_label;
static lv_obj_t *angle_label;

// Eye dimensions
static const int EYE_DIAMETER = 80;
static const int IRIS_DIAMETER = 50;
static const int PUPIL_DIAMETER = 20;

// Eye movement constraints - ensure iris never leaves sclera
static const int MAX_IRIS_OFFSET = (EYE_DIAMETER - IRIS_DIAMETER) / 2; // Maximum pixels iris can move from center

// Eyelid dimensions
static const int EYELID_WIDTH = EYE_DIAMETER + 10;  // Slightly wider than eye
static const int EYELID_HEIGHT = 30;                // Height of each eyelid
static const int NORMAL_EYELID_OFFSET = 5;          // Normal position (slightly covering eye)
static const int BLINK_EYELID_OFFSET = EYE_DIAMETER / 2; // Blink position (covering center)

// IMU sensitivity settings
static const float IMU_SENSITIVITY = 0.02f; // Sensitivity for acceleration-based movement

// Touch event callback for screen interaction (blinking)
static void screen_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_CLICKED) {
        Serial.println("Screen touched - eyes blink!");
        
        // Provide haptic feedback
        instance.vibrator();
        
        // Animate eyelids to close and open
        lv_anim_t upper_anim, lower_anim;
        
        // Upper eyelid animation (moves down to center)
        lv_anim_init(&upper_anim);
        lv_anim_set_var(&upper_anim, left_upper_eyelid);
        lv_anim_set_exec_cb(&upper_anim, [](void *obj, int32_t value) {
            lv_obj_set_y((lv_obj_t*)obj, value);
            // Mirror for right eye
            lv_obj_set_y(right_upper_eyelid, value);
        });
        lv_anim_set_values(&upper_anim, lv_obj_get_y(left_upper_eyelid), lv_obj_get_y(left_upper_eyelid) + BLINK_EYELID_OFFSET);
        lv_anim_set_duration(&upper_anim, 100);
        lv_anim_set_path_cb(&upper_anim, lv_anim_path_ease_in_out);
        lv_anim_set_playback_duration(&upper_anim, 100);
        lv_anim_start(&upper_anim);
        
        // Lower eyelid animation (moves up to center)
        lv_anim_init(&lower_anim);
        lv_anim_set_var(&lower_anim, left_lower_eyelid);
        lv_anim_set_exec_cb(&lower_anim, [](void *obj, int32_t value) {
            lv_obj_set_y((lv_obj_t*)obj, value);
            // Mirror for right eye
            lv_obj_set_y(right_lower_eyelid, value);
        });
        lv_anim_set_values(&lower_anim, lv_obj_get_y(left_lower_eyelid), lv_obj_get_y(left_lower_eyelid) - BLINK_EYELID_OFFSET);
        lv_anim_set_duration(&lower_anim, 100);
        lv_anim_set_path_cb(&lower_anim, lv_anim_path_ease_in_out);
        lv_anim_set_playback_duration(&lower_anim, 100);
        lv_anim_start(&lower_anim);
    }
}

// Calculate pitch and roll from accelerometer data for display purposes
void calculateAngles(int16_t accel_x, int16_t accel_y, int16_t accel_z, float &pitch, float &roll) {
    // Convert to floating point for calculations
    float ax = (float)accel_x;
    float ay = (float)accel_y;
    float az = (float)accel_z;
    
    // Calculate pitch (forward/backward tilt)
    // Horizontal: pitch = 0°, Vertical: pitch = -90°
    pitch = atan2(ax, sqrt(ay * ay + az * az)) * 180.0 / M_PI;
    
    // Calculate roll (left/right tilt)  
    // Horizontal: roll = +180°, Vertical: roll = 0°
    roll = atan2(ay, az) * 180.0 / M_PI;
}

void updateEyePosition(int16_t accel_x, int16_t accel_y, int16_t accel_z) {
    // Calculate pitch and roll angles for display
    float pitch, roll;
    calculateAngles(accel_x, accel_y, accel_z, pitch, roll);
    
    // Use raw acceleration to control eye movement - eyes "look where they're going"
    // Z+ is forward, so positive Z should make eyes look forward (up on screen)
    // Positive Y should make eyes look right
    // Eyes move in direction of acceleration (like looking where they're going)
    
    int iris_offset_x = (int)(accel_y * IMU_SENSITIVITY);   // Y acceleration -> left/right eye movement
    int iris_offset_y = (int)(-accel_z * IMU_SENSITIVITY);  // Z acceleration -> up/down eye movement (inverted: +Z forward = look up)
    
    // Constrain movement within the eye bounds to keep iris inside sclera
    iris_offset_x = constrain(iris_offset_x, -MAX_IRIS_OFFSET, MAX_IRIS_OFFSET);
    iris_offset_y = constrain(iris_offset_y, -MAX_IRIS_OFFSET, MAX_IRIS_OFFSET);
    
    // Calculate new iris positions (centered in eye + offset)
    int eye_center_x = EYE_DIAMETER / 2;
    int eye_center_y = EYE_DIAMETER / 2;
    int iris_radius = IRIS_DIAMETER / 2;
    
    int left_iris_x = eye_center_x - iris_radius + iris_offset_x;
    int left_iris_y = eye_center_y - iris_radius + iris_offset_y;
    int right_iris_x = eye_center_x - iris_radius + iris_offset_x;
    int right_iris_y = eye_center_y - iris_radius + iris_offset_y;
    
    // Update iris positions
    lv_obj_set_pos(left_iris, left_iris_x, left_iris_y);
    lv_obj_set_pos(right_iris, right_iris_x, right_iris_y);
    
    // Pupil should always be centered within the iris
    int pupil_center_pos = (IRIS_DIAMETER - PUPIL_DIAMETER) / 2;
    lv_obj_set_pos(left_pupil, pupil_center_pos, pupil_center_pos);
    lv_obj_set_pos(right_pupil, pupil_center_pos, pupil_center_pos);
    
    // Update displays with fixed-width formatting
    lv_label_set_text_fmt(accel_label, "X:%+5d Y:%+5d Z:%+5d", accel_x, accel_y, accel_z);
    lv_label_set_text_fmt(angle_label, "Pitch:%+6.1f° Roll:%+6.1f°", pitch, roll);
    
    // Debug output (less frequent)
    static unsigned long last_debug = 0;
    if (millis() - last_debug > 2000) { // Debug every 2000ms
        Serial.printf("Raw: X=%+5d, Y=%+5d, Z=%+5d\n", accel_x, accel_y, accel_z);
        Serial.printf("Angles: Pitch=%+6.1f°, Roll=%+6.1f°\n", pitch, roll);
        Serial.printf("Eye offset: X=%d (Y accel), Y=%d (-Z accel)\n", iris_offset_x, iris_offset_y);
        Serial.printf("Max iris offset: %d pixels (keeps iris within sclera)\n", MAX_IRIS_OFFSET);
        Serial.println("Eyes look in direction of acceleration (Z+ = forward/up)");
        last_debug = millis();
    }
}

void setup()
{
    // Initialize serial communication
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== Arduino Modo - IMU Eyes with Eyelids ===");
    Serial.println("Initializing watch...");
    
    // Initialize the LilyGoLib instance
    if (!instance.begin()) {
        Serial.println("ERROR: Failed to initialize watch!");
        return;
    }
    
    Serial.println("Watch initialized successfully");
    
    // Initialize LVGL GUI system
    beginLvglHelper(instance);
    Serial.println("LVGL initialized");
    
    // Set maximum brightness
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");
    
    // Configure and enable accelerometer
    instance.sensor.configAccelerometer();
    instance.sensor.enableAccelerometer();
    Serial.println("BMA423 accelerometer configured - eyes look where device is going");
    
    // Set black background for the screen
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_black(), 0);
    
    // Get screen dimensions
    lv_coord_t screen_width = lv_obj_get_width(lv_screen_active());
    lv_coord_t screen_height = lv_obj_get_height(lv_screen_active());
    
    Serial.printf("Screen dimensions: %dx%d\n", screen_width, screen_height);
    
    // Calculate eye positions - vertically centered, at horizontal edges
    lv_coord_t eye_radius = EYE_DIAMETER / 2;
    lv_coord_t vertical_center = screen_height / 2;
    
    // Left eye (sclera - white background)
    left_eye = lv_obj_create(lv_screen_active());
    lv_obj_set_size(left_eye, EYE_DIAMETER, EYE_DIAMETER);
    lv_obj_set_pos(left_eye, 0, vertical_center - eye_radius);
    lv_obj_set_style_bg_color(left_eye, lv_color_white(), 0);
    lv_obj_set_style_border_width(left_eye, 0, 0);
    lv_obj_set_style_radius(left_eye, eye_radius, 0);
    lv_obj_clear_flag(left_eye, LV_OBJ_FLAG_SCROLLABLE);
    
    // Right eye (sclera - white background)
    right_eye = lv_obj_create(lv_screen_active());
    lv_obj_set_size(right_eye, EYE_DIAMETER, EYE_DIAMETER);
    lv_obj_set_pos(right_eye, screen_width - EYE_DIAMETER, vertical_center - eye_radius);
    lv_obj_set_style_bg_color(right_eye, lv_color_white(), 0);
    lv_obj_set_style_border_width(right_eye, 0, 0);
    lv_obj_set_style_radius(right_eye, eye_radius, 0);
    lv_obj_clear_flag(right_eye, LV_OBJ_FLAG_SCROLLABLE);
    
    // Add iris to the eyes (blue circles) - initially centered
    lv_coord_t iris_radius = IRIS_DIAMETER / 2;
    lv_coord_t eye_center_x = EYE_DIAMETER / 2;
    lv_coord_t eye_center_y = EYE_DIAMETER / 2;
    
    // Left iris (blue)
    left_iris = lv_obj_create(left_eye);
    lv_obj_set_size(left_iris, IRIS_DIAMETER, IRIS_DIAMETER);
    lv_obj_set_pos(left_iris, eye_center_x - iris_radius, eye_center_y - iris_radius);
    lv_obj_set_style_bg_color(left_iris, lv_color_hex(0x0080FF), 0);
    lv_obj_set_style_border_width(left_iris, 0, 0);
    lv_obj_set_style_radius(left_iris, iris_radius, 0);
    lv_obj_clear_flag(left_iris, LV_OBJ_FLAG_SCROLLABLE);
    
    // Right iris (blue)
    right_iris = lv_obj_create(right_eye);
    lv_obj_set_size(right_iris, IRIS_DIAMETER, IRIS_DIAMETER);
    lv_obj_set_pos(right_iris, eye_center_x - iris_radius, eye_center_y - iris_radius);
    lv_obj_set_style_bg_color(right_iris, lv_color_hex(0x0080FF), 0);
    lv_obj_set_style_border_width(right_iris, 0, 0);
    lv_obj_set_style_radius(right_iris, iris_radius, 0);
    lv_obj_clear_flag(right_iris, LV_OBJ_FLAG_SCROLLABLE);
    
    // Add pupils to the iris (smaller black circles) - perfectly centered in iris
    int pupil_center_pos = (IRIS_DIAMETER - PUPIL_DIAMETER) / 2;
    
    // Left pupil (black)
    left_pupil = lv_obj_create(left_iris);
    lv_obj_set_size(left_pupil, PUPIL_DIAMETER, PUPIL_DIAMETER);
    lv_obj_set_pos(left_pupil, pupil_center_pos, pupil_center_pos);
    lv_obj_set_style_bg_color(left_pupil, lv_color_black(), 0);
    lv_obj_set_style_border_width(left_pupil, 0, 0);
    lv_obj_set_style_radius(left_pupil, PUPIL_DIAMETER / 2, 0);
    lv_obj_clear_flag(left_pupil, LV_OBJ_FLAG_SCROLLABLE);
    
    // Right pupil (black)
    right_pupil = lv_obj_create(right_iris);
    lv_obj_set_size(right_pupil, PUPIL_DIAMETER, PUPIL_DIAMETER);
    lv_obj_set_pos(right_pupil, pupil_center_pos, pupil_center_pos);
    lv_obj_set_style_bg_color(right_pupil, lv_color_black(), 0);
    lv_obj_set_style_border_width(right_pupil, 0, 0);
    lv_obj_set_style_radius(right_pupil, PUPIL_DIAMETER / 2, 0);
    lv_obj_clear_flag(right_pupil, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create eyelids - black rectangles with rounded corners that occlude the eyes
    
    // Left upper eyelid
    left_upper_eyelid = lv_obj_create(lv_screen_active());
    lv_obj_set_size(left_upper_eyelid, EYELID_WIDTH, EYELID_HEIGHT);
    lv_obj_set_pos(left_upper_eyelid, -5, vertical_center - eye_radius - NORMAL_EYELID_OFFSET);
    lv_obj_set_style_bg_color(left_upper_eyelid, lv_color_black(), 0);
    lv_obj_set_style_border_width(left_upper_eyelid, 0, 0);
    lv_obj_set_style_radius(left_upper_eyelid, 15, 0);  // Rounded corners
    lv_obj_clear_flag(left_upper_eyelid, LV_OBJ_FLAG_SCROLLABLE);
    
    // Right upper eyelid
    right_upper_eyelid = lv_obj_create(lv_screen_active());
    lv_obj_set_size(right_upper_eyelid, EYELID_WIDTH, EYELID_HEIGHT);
    lv_obj_set_pos(right_upper_eyelid, screen_width - EYE_DIAMETER - 5, vertical_center - eye_radius - NORMAL_EYELID_OFFSET);
    lv_obj_set_style_bg_color(right_upper_eyelid, lv_color_black(), 0);
    lv_obj_set_style_border_width(right_upper_eyelid, 0, 0);
    lv_obj_set_style_radius(right_upper_eyelid, 15, 0);  // Rounded corners
    lv_obj_clear_flag(right_upper_eyelid, LV_OBJ_FLAG_SCROLLABLE);
    
    // Left lower eyelid
    left_lower_eyelid = lv_obj_create(lv_screen_active());
    lv_obj_set_size(left_lower_eyelid, EYELID_WIDTH, EYELID_HEIGHT);
    lv_obj_set_pos(left_lower_eyelid, -5, vertical_center + eye_radius - EYELID_HEIGHT + NORMAL_EYELID_OFFSET);
    lv_obj_set_style_bg_color(left_lower_eyelid, lv_color_black(), 0);
    lv_obj_set_style_border_width(left_lower_eyelid, 0, 0);
    lv_obj_set_style_radius(left_lower_eyelid, 15, 0);  // Rounded corners
    lv_obj_clear_flag(left_lower_eyelid, LV_OBJ_FLAG_SCROLLABLE);
    
    // Right lower eyelid
    right_lower_eyelid = lv_obj_create(lv_screen_active());
    lv_obj_set_size(right_lower_eyelid, EYELID_WIDTH, EYELID_HEIGHT);
    lv_obj_set_pos(right_lower_eyelid, screen_width - EYE_DIAMETER - 5, vertical_center + eye_radius - EYELID_HEIGHT + NORMAL_EYELID_OFFSET);
    lv_obj_set_style_bg_color(right_lower_eyelid, lv_color_black(), 0);
    lv_obj_set_style_border_width(right_lower_eyelid, 0, 0);
    lv_obj_set_style_radius(right_lower_eyelid, 15, 0);  // Rounded corners
    lv_obj_clear_flag(right_lower_eyelid, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create acceleration display label
    accel_label = lv_label_create(lv_screen_active());
    lv_label_set_text(accel_label, "X:    0 Y:    0 Z:    0");
    lv_obj_set_style_text_color(accel_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(accel_label, &lv_font_montserrat_12, 0);
    lv_obj_align(accel_label, LV_ALIGN_BOTTOM_MID, 0, -25);
    
    // Create angle display label
    angle_label = lv_label_create(lv_screen_active());
    lv_label_set_text(angle_label, "Pitch:   0.0° Roll:   0.0°");
    lv_obj_set_style_text_color(angle_label, lv_color_hex(0x00FF80), 0); // Green color
    lv_obj_set_style_text_font(angle_label, &lv_font_montserrat_12, 0);
    lv_obj_align(angle_label, LV_ALIGN_BOTTOM_MID, 0, -10);
    
    // Add touch event to the screen for blinking
    lv_obj_add_event_cb(lv_screen_active(), screen_event_cb, LV_EVENT_CLICKED, NULL);
    
    Serial.println("IMU-controlled eyes with eyelids created!");
    Serial.printf("Eye anatomy: Sclera (white, %dpx) -> Iris (blue, %dpx) -> Pupil (black, %dpx)\n", 
                 EYE_DIAMETER, IRIS_DIAMETER, PUPIL_DIAMETER);
    Serial.printf("Eyelids: Black rectangles (%dx%d) with rounded corners\n", EYELID_WIDTH, EYELID_HEIGHT);
    Serial.printf("Max iris movement: %d pixels (keeps iris within sclera)\n", MAX_IRIS_OFFSET);
    Serial.println("ACCELERATION-BASED EYE MOVEMENT:");
    Serial.println("  Z+ = Forward -> Eyes look UP");
    Serial.println("  Y+ = Right -> Eyes look RIGHT");
    Serial.println("  Eyes look in direction of acceleration (like looking where they're going)");
    Serial.println("Touch screen to blink with eyelid animation!");
    
    // Print device information
    Serial.printf("Device: T-Watch S3\n");
    Serial.printf("Battery: %.2fV (%d%%)\n", 
                 instance.pmu.getBattVoltage() / 1000.0, 
                 instance.pmu.getBatteryPercent());
}

void loop()
{
    // LVGL task processing - must be called regularly
    lv_timer_handler();
    
    // Update eye position based on IMU data
    int16_t accel_x, accel_y, accel_z;
    instance.sensor.getAccelerometer(accel_x, accel_y, accel_z);
    updateEyePosition(accel_x, accel_y, accel_z);
    
    // Small delay to prevent excessive CPU usage
    delay(50); // 50ms delay for smooth IMU updates (20 FPS)
    
    // Optional: Add periodic status updates every 30 seconds
    static unsigned long last_update = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_update > 30000) {
        Serial.printf("Status - Battery: %.2fV (%d%%), Uptime: %lu ms\n", 
                     instance.pmu.getBattVoltage() / 1000.0, 
                     instance.pmu.getBatteryPercent(),
                     current_time);
        last_update = current_time;
    }
}
