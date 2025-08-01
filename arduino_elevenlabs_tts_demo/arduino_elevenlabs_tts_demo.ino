/*
  Arduino ElevenLabs TTS Demo for T-Watch S3
  This example uses the ElevenLabs API for high-quality, natural speech synthesis
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// UI elements
lv_obj_t *status_label;
lv_obj_t *result_label;

// Test phrases
const char* test_phrases[] = {
    "hello",
    "world",
    "test",
    "audio"
};
int current_phrase_index = 0;

// WiFi credentials (you'll need to set these)
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ElevenLabs API configuration
const char* ELEVENLABS_API_KEY = "YOUR_ELEVENLABS_API_KEY"; // Get from elevenlabs.io
const char* ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"; // Rachel voice (you can change this)
const char* ELEVENLABS_API_URL = "https://api.elevenlabs.io/v1/text-to-speech/";

// Audio buffer for downloaded audio
uint8_t* audio_buffer = NULL;
size_t audio_buffer_size = 0;

// Generate speech using ElevenLabs API
static bool generate_elevenlabs_speech(const char* text) {
    Serial.printf("Generating ElevenLabs speech for: %s\n", text);
    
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
    doc["model_id"] = "eleven_monolingual_v1"; // Use the standard model
    doc["voice_settings"]["stability"] = 0.5;
    doc["voice_settings"]["similarity_boost"] = 0.5;
    doc["output_format"] = "wav"; // Request WAV format instead of MP3
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    Serial.printf("Sending request to: %s\n", url.c_str());
    Serial.printf("Payload: %s\n", jsonString.c_str());
    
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
                Serial.printf("Successfully downloaded %d bytes of audio\n", bytesRead);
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

static void speak_text_elevenlabs(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Getting ElevenLabs speech...");
    }
    
    // Generate speech using ElevenLabs API
    if (generate_elevenlabs_speech(text)) {
        Serial.printf("Playing ElevenLabs speech: %d bytes\n", audio_buffer_size);
        
        if (status_label) {
            lv_label_set_text(status_label, "Playing ElevenLabs speech...");
        }
        
        // Play the audio using LilyGo player
        // Note: ElevenLabs returns MP3 format, but LilyGo player expects WAV
        // For now, we'll try to play it directly (may need conversion)
        instance.player.playWAV(audio_buffer, audio_buffer_size);
        
        // Wait for playback (estimate duration)
        int duration_ms = 3000; // 3 seconds for ElevenLabs speech
        delay(duration_ms + 500); // Extra buffer
        
        // Free the audio buffer
        free(audio_buffer);
        audio_buffer = NULL;
        audio_buffer_size = 0;
    } else {
        Serial.printf("Failed to get ElevenLabs speech for: %s\n", text);
        delay(1000);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "ElevenLabs TTS Complete");
    }
}

static void run_tts_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test with ElevenLabs
    speak_text_elevenlabs(phrase);
    
    // Update UI
    if (result_label) {
        lv_label_set_text_fmt(result_label, "Last: \"%s\"", phrase);
    }
    
    // Move to next phrase
    current_phrase_index = (current_phrase_index + 1) % (sizeof(test_phrases) / sizeof(test_phrases[0]));
    
    Serial.printf("=== Test Complete ===\n\n");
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

    // Create UI
    Serial.println("Creating ElevenLabs TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "ElevenLabs TTS Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Waiting for first test...");
    lv_obj_align(result_label, LV_ALIGN_CENTER, 0, 0);
    
    Serial.println("ElevenLabs TTS demo screen created successfully");
    Serial.println("Starting automatic ElevenLabs TTS tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

void loop()
{
    lv_task_handler();
    
    // Only run tests if WiFi is connected
    if (WiFi.status() == WL_CONNECTED) {
        // Run tests automatically every 15 seconds (longer for API requests)
        static unsigned long last_test_time = 0;
        unsigned long current_time = millis();
        
        if (current_time - last_test_time > 15000) {
            run_tts_test();
            last_test_time = current_time;
        }
    } else {
        // Try to reconnect WiFi
        static unsigned long last_wifi_attempt = 0;
        unsigned long current_time = millis();
        
        if (current_time - last_wifi_attempt > 10000) {
            Serial.println("Attempting to reconnect WiFi...");
            WiFi.reconnect();
            last_wifi_attempt = current_time;
        }
        
        if (status_label) {
            lv_label_set_text(status_label, "WiFi disconnected");
        }
    }
    
    delay(5);
} 