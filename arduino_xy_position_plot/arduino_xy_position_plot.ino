/*
  Arduino X-Y Position Plot for T-Watch S3
  This example shows 2D position tracking with X-Y plotting
  Displays the movement path using simple LVGL widgets
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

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
float motionThreshold = 0.05;
float velocityThreshold = 0.01;

// X-Y Plot configuration
#define PLOT_SIZE 200
#define PLOT_POINTS 50
#define PLOT_SCALE 30.0 // Scale factor for position values

// Position history for plotting
float plotX[PLOT_POINTS];
float plotY[PLOT_POINTS];
int plotIndex = 0;
bool plotFull = false;

// UI elements
lv_obj_t *position_label;
lv_obj_t *velocity_label;
lv_obj_t *status_label;
lv_obj_t *reset_button;

// X-Y Plot container and points
lv_obj_t *plot_container;
lv_obj_t *plot_points[PLOT_POINTS];
lv_obj_t *current_position_marker;
lv_obj_t *origin_marker;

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
    
    // Clear plot history
    for (int i = 0; i < PLOT_POINTS; i++) {
        plotX[i] = 0;
        plotY[i] = 0;
        if (plot_points[i]) {
            lv_obj_add_flag(plot_points[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    plotIndex = 0;
    plotFull = false;
    
    Serial.println("Position reset to origin");
}

static void reset_button_callback(lv_event_t *e) {
    reset_position();
}

static void update_xy_plot() {
    if (!plot_container) return;
    
    // Update plot history
    plotX[plotIndex] = positionX;
    plotY[plotIndex] = positionY;
    
    // Create or update plot point
    if (!plot_points[plotIndex]) {
        plot_points[plotIndex] = lv_obj_create(plot_container);
        lv_obj_set_size(plot_points[plotIndex], 4, 4);
        lv_obj_set_style_bg_color(plot_points[plotIndex], lv_color_hex(0x00FF00), 0);
        lv_obj_set_style_bg_opa(plot_points[plotIndex], LV_OPA_COVER, 0);
        lv_obj_set_style_radius(plot_points[plotIndex], 2, 0);
        lv_obj_clear_flag(plot_points[plotIndex], LV_OBJ_FLAG_SCROLLABLE);
    }
    
    // Position the plot point
    int x = PLOT_SIZE/2 + (int)(positionX * PLOT_SCALE);
    int y = PLOT_SIZE/2 - (int)(positionY * PLOT_SCALE);
    x = constrain(x, 2, PLOT_SIZE-3);
    y = constrain(y, 2, PLOT_SIZE-3);
    
    lv_obj_set_pos(plot_points[plotIndex], x, y);
    lv_obj_clear_flag(plot_points[plotIndex], LV_OBJ_FLAG_HIDDEN);
    
    // Update current position marker
    if (current_position_marker) {
        int currentX = PLOT_SIZE/2 + (int)(positionX * PLOT_SCALE);
        int currentY = PLOT_SIZE/2 - (int)(positionY * PLOT_SCALE);
        currentX = constrain(currentX, 5, PLOT_SIZE-6);
        currentY = constrain(currentY, 5, PLOT_SIZE-6);
        lv_obj_set_pos(current_position_marker, currentX - 5, currentY - 5);
    }
    
    // Update plot index
    plotIndex = (plotIndex + 1) % PLOT_POINTS;
    if (plotIndex == 0) {
        plotFull = true;
    }
    
    // Hide old points if plot is full
    if (plotFull) {
        lv_obj_add_flag(plot_points[plotIndex], LV_OBJ_FLAG_HIDDEN);
    }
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
            
            // Update X-Y plot
            update_xy_plot();
            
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
                    "Moving: %s | Points: %d", isMoving ? "YES" : "NO", plotFull ? PLOT_POINTS : plotIndex);
                lv_label_set_text(status_label, status_text);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 X-Y Position Plot ===");
    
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
    
    // Initialize plot arrays
    for (int i = 0; i < PLOT_POINTS; i++) {
        plotX[i] = 0;
        plotY[i] = 0;
        plot_points[i] = nullptr;
    }
    
    // Create the main screen
    Serial.println("Creating X-Y position plot screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Initializing...");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 5);
    
    // Create X-Y plot container
    plot_container = lv_obj_create(lv_screen_active());
    lv_obj_set_size(plot_container, PLOT_SIZE, PLOT_SIZE);
    lv_obj_align_to(plot_container, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_set_style_bg_color(plot_container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_border_color(plot_container, lv_color_hex(0x333333), 0);
    lv_obj_set_style_border_width(plot_container, 1, 0);
    lv_obj_clear_flag(plot_container, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create origin marker
    origin_marker = lv_obj_create(plot_container);
    lv_obj_set_size(origin_marker, 6, 6);
    lv_obj_set_pos(origin_marker, PLOT_SIZE/2 - 3, PLOT_SIZE/2 - 3);
    lv_obj_set_style_bg_color(origin_marker, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(origin_marker, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(origin_marker, 3, 0);
    lv_obj_clear_flag(origin_marker, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create current position marker
    current_position_marker = lv_obj_create(plot_container);
    lv_obj_set_size(current_position_marker, 10, 10);
    lv_obj_set_style_bg_color(current_position_marker, lv_color_hex(0xFF0000), 0);
    lv_obj_set_style_bg_opa(current_position_marker, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(current_position_marker, 5, 0);
    lv_obj_clear_flag(current_position_marker, LV_OBJ_FLAG_SCROLLABLE);
    
    // Create labels for data display
    velocity_label = lv_label_create(lv_screen_active());
    lv_label_set_text(velocity_label, "Velocity:\nX: 0.000\nY: 0.000\nZ: 0.000");
    lv_obj_align_to(velocity_label, plot_container, LV_ALIGN_OUT_BOTTOM_LEFT, 0, 5);
    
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
    
    Serial.println("X-Y position plot screen created successfully");
    Serial.println("Move the watch to see the 2D movement path");
    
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