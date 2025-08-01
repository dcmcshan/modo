/*
  Arduino ElevenLabs Simple TTS Demo for T-Watch S3
  Based on the official LilyGoLib playWAV demo pattern
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ElevenLabs API configuration
const char* ELEVENLABS_API_KEY = "YOUR_ELEVENLABS_API_KEY";
const char* ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"; // Rachel voice
const char* ELEVENLABS_API_URL = "https://api.elevenlabs.io/v1/text-to-speech/";

// Audio buffer
uint8_t* audio_buffer = NULL;
size_t audio_buffer_size = 0;

// Generate speech using ElevenLabs API
static bool generate_elevenlabs_speech(const char* text) {
    Serial.printf("Getting ElevenLabs speech for: %s\n", text);
    
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected");
        return false;
    }
    
    HTTPClient http;
    String url = String(ELEVENLABS_API_URL) + String(ELEVENLABS_VOICE_ID);
    http.begin(url);
    
    // Set headers
    http.addHeader("Content-Type", "application/json");
    http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
    
    // Create JSON payload
    DynamicJsonDocument doc(1024);
    doc["text"] = text;
    doc["model_id"] = "eleven_monolingual_v1";
    doc["voice_settings"]["stability"] = 0.5;
    doc["voice_settings"]["similarity_boost"] = 0.5;
    doc["output_format"] = "wav"; // Request WAV format
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    Serial.printf("Sending request to: %s\n", url.c_str());
    
    // Send POST request
    int httpCode = http.POST(jsonString);
    
    if (httpCode == HTTP_CODE_OK) {
        Serial.println("ElevenLabs API request successful");
        
        // Get the audio data
        int contentLength = http.getSize();
        Serial.printf("Audio content length: %d bytes\n", contentLength);
        
        if (contentLength > 0) {
            // Free previous buffer if exists
            if (audio_buffer) {
                free(audio_buffer);
            }
            
            // Allocate new buffer
            audio_buffer = (uint8_t*)malloc(contentLength);
            if (!audio_buffer) {
                Serial.println("Failed to allocate audio buffer");
                http.end();
                return false;
            }
            
            // Read the audio data
            WiFiClient* stream = http.getStreamPtr();
            int bytesRead = 0;
            while (http.connected() && bytesRead < contentLength) {
                int available = stream->available();
                if (available > 0) {
                    int toRead = min(available, contentLength - bytesRead);
                    int read = stream->readBytes(audio_buffer + bytesRead, toRead);
                    bytesRead += read;
                }
                delay(1);
            }
            
            if (bytesRead == contentLength) {
                audio_buffer_size = bytesRead;
                Serial.printf("Successfully downloaded %d bytes of WAV audio\n", bytesRead);
                http.end();
                return true;
            } else {
                Serial.printf("Incomplete download: %d/%d bytes\n", bytesRead, contentLength);
                free(audio_buffer);
                audio_buffer = NULL;
                audio_buffer_size = 0;
            }
        }
    } else {
        Serial.printf("HTTP request failed, error: %s\n", http.errorToString(httpCode).c_str());
        Serial.printf("Response: %s\n", http.getString().c_str());
    }
    
    http.end();
    return false;
}

static void event_handler(lv_event_t *e)
{
    Serial.println("Play ElevenLabs TTS...");
    
    // Generate speech for "hello world"
    if (generate_elevenlabs_speech("hello world")) {
        // Play the WAV audio using the same pattern as the official demo
        instance.player.playWAV(audio_buffer, audio_buffer_size);
        
        // Wait for playback
        delay(3000);
        
        // Free the buffer
        free(audio_buffer);
        audio_buffer = NULL;
        audio_buffer_size = 0;
    } else {
        Serial.println("Failed to generate speech");
    }
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 ElevenLabs Simple TTS Demo ===");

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
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected successfully");
        Serial.printf("IP address: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\nWiFi connection failed");
        Serial.println("Please update WiFi credentials in the code");
    }

    // Create UI - following the exact pattern of the official demo
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "ElevenLabs TTS");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Play TTS");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("ElevenLabs TTS demo ready - tap the button to test!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 