/**
 * @file      arduino-modo.ino
 * @author    Modo Project
 * @license   MIT
 * @copyright Copyright (c) 2025 Modo Project
 * @date      2025-01-23
 * @brief     Basic Hello World for T-Watch S3
 */

#include <LilyGoLib.h>
#include <LV_Helper.h>

// Button counter for interactive demo
static uint8_t button_counter = 0;

// Button event callback
static void btn_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target_obj(e);
    
    if (code == LV_EVENT_CLICKED) {
        button_counter++;
        
        // Get the button label and update text
        lv_obj_t *label = lv_obj_get_child(btn, 0);
        lv_label_set_text_fmt(label, "Clicked: %d", button_counter);
        
        // Print to serial
        Serial.printf("Button clicked: %d times\n", button_counter);
        
        // Provide haptic feedback
        instance.vibrator();
    }
}

void setup()
{
    // Initialize serial communication
    // Note: Enable "USB CDC On Boot" in Arduino IDE Tools menu for serial output
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("=== Arduino Modo - T-Watch S3 Hello World ===");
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
    
    // Create main title label
    lv_obj_t *title_label = lv_label_create(lv_screen_active());
    lv_label_set_text(title_label, "Arduino Modo");
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0x0080FF), 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 20);
    
    // Create hello world label
    lv_obj_t *hello_label = lv_label_create(lv_screen_active());
    lv_label_set_text(hello_label, "Hello World!");
    lv_obj_set_style_text_font(hello_label, &lv_font_montserrat_16, 0);
    lv_obj_align(hello_label, LV_ALIGN_CENTER, 0, -20);
    
    // Create system info label
    lv_obj_t *info_label = lv_label_create(lv_screen_active());
    lv_label_set_text_fmt(info_label, "Battery: %.2fV (%d%%)", 
                         instance.pmu.getBattVoltage() / 1000.0, 
                         instance.pmu.getBatteryPercent());
    lv_obj_set_style_text_font(info_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(info_label, lv_color_hex(0x808080), 0);
    lv_obj_align_to(info_label, hello_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    
    // Create interactive button
    lv_obj_t *btn = lv_button_create(lv_screen_active());
    lv_obj_set_size(btn, 120, 50);
    lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -30);
    
    // Add button label
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Touch Me!");
    lv_obj_center(btn_label);
    
    Serial.println("GUI setup complete");
    Serial.println("Touch the button to interact!");
    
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
    
    // Small delay to prevent excessive CPU usage
    delay(2);
    
    // Optional: Add periodic status updates every 10 seconds
    static unsigned long last_update = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_update > 10000) {
        Serial.printf("Status - Battery: %.2fV (%d%%), Uptime: %lu ms\n", 
                     instance.pmu.getBattVoltage() / 1000.0, 
                     instance.pmu.getBatteryPercent(),
                     current_time);
        last_update = current_time;
    }
}
