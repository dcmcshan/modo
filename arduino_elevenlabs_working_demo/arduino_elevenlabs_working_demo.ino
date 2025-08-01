/*
  Arduino ElevenLabs TTS Demo for T-Watch S3
  Based on the working hello WAV demo pattern
  Uses ElevenLabs API for high-quality TTS
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// WiFi Configuration - UPDATE THESE
const char* ssid = "The Chateau";
const char* password = "thechateau";

// ElevenLabs Configuration - UPDATE THESE
const char* elevenlabs_api_key = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590";
const char* voice_id = "21m00Tcm4TlvDq8ikWAM"; // Rachel voice (good quality)

// ElevenLabs API endpoint
const char* elevenlabs_url = "https://api.elevenlabs.io/v1/text-to-speech/";

static void event_handler(lv_event_t *e)
{
    Serial.println("Generating TTS with ElevenLabs...");
    
    // Test with a simple message
    const char* text_to_speak = "Hello from ElevenLabs! This is natural sounding speech.";
    
    // Generate speech
    uint8_t* audio_data = NULL;
    size_t audio_size = 0;
    
    if (generate_elevenlabs_speech(text_to_speak, &audio_data, &audio_size)) {
        Serial.println("TTS generated successfully, playing audio...");
        
        // Play the generated WAV using the same pattern as the working hello demo
        Serial.println("Playing WAV audio with LilyGo player...");
        instance.player.playWAV(audio_data, audio_size);
        
        // Free the allocated memory
        free(audio_data);
        
        Serial.println("TTS playback started");
    } else {
        Serial.println("Failed to generate TTS");
    }
}

bool generate_elevenlabs_speech(const char* text, uint8_t** audio_data, size_t* audio_size) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected!");
        return false;
    }
    
    HTTPClient http;
    http.begin(String(elevenlabs_url) + voice_id);
    
    // Set headers
    http.addHeader("Content-Type", "application/json");
    http.addHeader("xi-api-key", elevenlabs_api_key);
    http.addHeader("Accept", "audio/wav"); // Request WAV format
    http.addHeader("User-Agent", "T-Watch-S3/1.0");
    
    // Create JSON payload
    DynamicJsonDocument doc(1024);
    doc["text"] = text;
    doc["model_id"] = "eleven_monolingual_v1";
    doc["voice_settings"]["stability"] = 0.5;
    doc["voice_settings"]["similarity_boost"] = 0.5;
    doc["output_format"] = "wav"; // Request WAV format directly
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    Serial.println("Sending request to ElevenLabs...");
    Serial.println("Text: " + String(text));
    
    int httpResponseCode = http.POST(jsonString);
    
    if (httpResponseCode == 200) {
        Serial.println("ElevenLabs API request successful");
        
        // Get the audio data
        int contentLength = http.getSize();
        Serial.println("Audio size: " + String(contentLength) + " bytes");
        
        if (contentLength > 0) {
            // Allocate memory for audio data
            *audio_data = (uint8_t*)malloc(contentLength);
            if (*audio_data == NULL) {
                Serial.println("Failed to allocate memory for audio");
                http.end();
                return false;
            }
            
            // Get the audio data
            WiFiClient* stream = http.getStreamPtr();
            int bytesRead = 0;
            int totalBytesRead = 0;
            
            while (totalBytesRead < contentLength) {
                bytesRead = stream->readBytes(*audio_data + totalBytesRead, contentLength - totalBytesRead);
                if (bytesRead <= 0) break;
                totalBytesRead += bytesRead;
            }
            
            *audio_size = totalBytesRead;
            Serial.println("Downloaded " + String(totalBytesRead) + " bytes of audio");
            
            // Debug: Check if it looks like WAV data
            if (totalBytesRead > 44) {
                Serial.print("First 12 bytes: ");
                for (int i = 0; i < 12; i++) {
                    Serial.printf("%02X ", (*audio_data)[i]);
                }
                Serial.println();
                
                // Check WAV header
                if ((*audio_data)[0] == 'R' && (*audio_data)[1] == 'I' && 
                    (*audio_data)[2] == 'F' && (*audio_data)[3] == 'F' &&
                    (*audio_data)[8] == 'W' && (*audio_data)[9] == 'A' && 
                    (*audio_data)[10] == 'V' && (*audio_data)[11] == 'E') {
                    Serial.println("✓ Valid WAV header detected");
                } else {
                    Serial.println("✗ Invalid WAV header - may be MP3 or other format");
                }
            }
            
            http.end();
            return true;
        } else {
            Serial.println("No audio data received");
            http.end();
            return false;
        }
    } else {
        Serial.println("ElevenLabs API request failed");
        Serial.println("HTTP Response Code: " + String(httpResponseCode));
        Serial.println("Response: " + http.getString());
        http.end();
        return false;
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 ElevenLabs TTS Demo ===");

    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");

    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");

    // Set brightness to maximum
    Serial.println("Setting brightness to maximum...");
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");

    // Turn on the audio power
    Serial.println("Turning on audio power...");
    instance.powerControl(POWER_SPEAK, true);
    Serial.println("Audio power turned on");

    // Connect to WiFi
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    
    int wifi_attempts = 0;
    while (WiFi.status() != WL_CONNECTED && wifi_attempts < 20) {
        delay(1000);
        Serial.print(".");
        wifi_attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected!");
        Serial.println("IP address: " + WiFi.localIP().toString());
    } else {
        Serial.println("\nWiFi connection failed!");
    }

    // Create UI - following the exact pattern of the working hello demo
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "ElevenLabs TTS Test");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Generate TTS");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("ElevenLabs TTS demo ready - tap the button to generate speech!");
    Serial.println("IMPORTANT: Update WiFi and API credentials in the code!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 