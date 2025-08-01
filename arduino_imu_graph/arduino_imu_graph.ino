/*
  Arduino IMU Graph for T-Watch S3
  This example shows real-time accelerometer data as a scrolling graph
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Graph configuration
#define GRAPH_WIDTH 240
#define GRAPH_HEIGHT 120
#define GRAPH_POINTS 120
#define GRAPH_UPDATE_RATE 50 // Hz

// Data arrays for the graph
float accelDataX[GRAPH_POINTS];
float accelDataY[GRAPH_POINTS];
float accelDataZ[GRAPH_POINTS];
int dataIndex = 0;
bool dataFull = false;

// Calibration offsets
float offsetX = 0, offsetY = 0, offsetZ = 0;
bool isCalibrated = false;
unsigned long calibrationStart = 0;
const unsigned long CALIBRATION_TIME = 2000; // 2 seconds

// UI elements
lv_obj_t *graph;
lv_obj_t *status_label;
lv_obj_t *values_label;
lv_obj_t *calibration_label;

// Graph series
lv_chart_series_t *seriesX;
lv_chart_series_t *seriesY;
lv_chart_series_t *seriesZ;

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
        int samples = CALIBRATION_TIME * GRAPH_UPDATE_RATE / 1000;
        offsetX /= samples;
        offsetY /= samples;
        offsetZ /= samples;
        
        // Adjust for gravity (should be around 1.0 in one axis when stationary)
        offsetZ -= 1.0; // Assuming Z is the gravity axis
        
        isCalibrated = true;
        
        if (calibration_label) {
            lv_label_set_text(calibration_label, "Calibrated!");
        }
        
        Serial.printf("Calibration complete - Offsets: X=%.3f, Y=%.3f, Z=%.3f\n", 
                     offsetX, offsetY, offsetZ);
    }
}

static void update_graph() {
    int16_t x, y, z;
    if (instance.sensor.getAccelerometer(x, y, z)) {
        // Apply calibration and convert to float
        float accelX = x / 1000.0 - offsetX;
        float accelY = y / 1000.0 - offsetY;
        float accelZ = z / 1000.0 - offsetZ;
        
        // Store data in arrays
        accelDataX[dataIndex] = accelX;
        accelDataY[dataIndex] = accelY;
        accelDataZ[dataIndex] = accelZ;
        
        // Update graph series
        if (seriesX && seriesY && seriesZ) {
            lv_chart_set_next_value(graph, seriesX, accelX * 100); // Scale for better visibility
            lv_chart_set_next_value(graph, seriesY, accelY * 100);
            lv_chart_set_next_value(graph, seriesZ, accelZ * 100);
        }
        
        // Update data index
        dataIndex = (dataIndex + 1) % GRAPH_POINTS;
        if (dataIndex == 0) {
            dataFull = true;
        }
        
        // Update values display
        if (values_label) {
            char values_text[128];
            snprintf(values_text, sizeof(values_text), 
                "X: %.3f\nY: %.3f\nZ: %.3f", accelX, accelY, accelZ);
            lv_label_set_text(values_label, values_text);
        }
        
        // Update status
        if (status_label) {
            float magnitude = sqrt(accelX * accelX + accelY * accelY + accelZ * accelZ);
            char status_text[64];
            snprintf(status_text, sizeof(status_text), "Motion: %.3f", magnitude);
            lv_label_set_text(status_label, status_text);
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== T-Watch S3 IMU Graph ===");
    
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
    
    // Initialize data arrays
    for (int i = 0; i < GRAPH_POINTS; i++) {
        accelDataX[i] = 0;
        accelDataY[i] = 0;
        accelDataZ[i] = 0;
    }
    
    // Create the main screen
    Serial.println("Creating IMU graph screen...");
    
    // Create status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Initializing...");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 5);
    
    // Create calibration label
    calibration_label = lv_label_create(lv_screen_active());
    lv_label_set_text(calibration_label, "Calibrating...");
    lv_obj_align_to(calibration_label, status_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    // Create the chart
    graph = lv_chart_create(lv_screen_active());
    lv_obj_set_size(graph, GRAPH_WIDTH - 20, GRAPH_HEIGHT);
    lv_obj_align_to(graph, calibration_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Configure chart
    lv_chart_set_point_count(graph, GRAPH_POINTS);
    lv_chart_set_range(graph, LV_CHART_AXIS_PRIMARY_Y, -200, 200); // Scaled range
    lv_chart_set_div_line_count(graph, 5, 5);
    
    // Create series
    seriesX = lv_chart_add_series(graph, lv_color_hex(0xFF0000), LV_CHART_AXIS_PRIMARY_Y); // Red
    seriesY = lv_chart_add_series(graph, lv_color_hex(0x00FF00), LV_CHART_AXIS_PRIMARY_Y); // Green
    seriesZ = lv_chart_add_series(graph, lv_color_hex(0x0000FF), LV_CHART_AXIS_PRIMARY_Y); // Blue
    
    // Create values label
    values_label = lv_label_create(lv_screen_active());
    lv_label_set_text(values_label, "X: 0.000\nY: 0.000\nZ: 0.000");
    lv_obj_align_to(values_label, graph, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
    
    Serial.println("IMU graph screen created successfully");
    Serial.println("Place the watch flat and still for 2 seconds for calibration");
    
    calibrationStart = millis();
}

void loop() {
    // Run calibration
    calibrate_accelerometer();
    
    // Update graph
    update_graph();
    
    // LVGL task processing
    lv_timer_handler();
    delay(1000 / GRAPH_UPDATE_RATE); // 50Hz update rate
} 