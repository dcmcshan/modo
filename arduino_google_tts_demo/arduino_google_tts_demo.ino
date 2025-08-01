/*
  Arduino Google TTS Demo for T-Watch S3
  This example uses esp8266-google-tts library for natural speech synthesis
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <google-tts.h>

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

// Google TTS instance
GoogleTTS tts;

// Generate WAV from Google TTS
static uint8_t* get_google_tts_wav(const char* text, int* wav_size) {
    Serial.printf("Getting Google TTS for: %s\n", text);
    
    // Get the TTS URL from Google
    String url = tts.getSpeechUrl(text, "en", "us");
    Serial.printf("Google TTS URL: %s\n", url.c_str());
    
    // Download the audio data
    HTTPClient http;
    http.begin(url);
    
    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("HTTP GET failed, error: %s\n", http.errorToString(httpCode).c_str());
        http.end();
        *wav_size = 0;
        return NULL;
    }
    
    // Get the audio data
    int contentLength = http.getSize();
    Serial.printf("Audio content length: %d bytes\n", contentLength);
    
    if (contentLength <= 0) {
        Serial.println("No audio content received");
        http.end();
        *wav_size = 0;
        return NULL;
    }
    
    // Allocate buffer for audio data
    uint8_t* audio_data = (uint8_t*)malloc(contentLength);
    if (!audio_data) {
        Serial.println("Failed to allocate audio buffer");
        http.end();
        *wav_size = 0;
        return NULL;
    }
    
    // Read the audio data
    WiFiClient* stream = http.getStreamPtr();
    int bytesRead = 0;
    while (http.connected() && bytesRead < contentLength) {
        int available = stream->available();
        if (available > 0) {
            int toRead = min(available, contentLength - bytesRead);
            int read = stream->readBytes(audio_data + bytesRead, toRead);
            bytesRead += read;
        }
        delay(1);
    }
    
    http.end();
    
    if (bytesRead != contentLength) {
        Serial.printf("Incomplete download: %d/%d bytes\n", bytesRead, contentLength);
        free(audio_data);
        *wav_size = 0;
        return NULL;
    }
    
    Serial.printf("Successfully downloaded %d bytes of audio\n", bytesRead);
    *wav_size = bytesRead;
    return audio_data;
}

static void speak_text_google(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Getting Google TTS...");
    }
    
    int wav_size;
    uint8_t* wav_data = get_google_tts_wav(text, &wav_size);
    
    if (wav_data && wav_size > 0) {
        Serial.printf("Playing Google TTS: %d bytes\n", wav_size);
        
        if (status_label) {
            lv_label_set_text(status_label, "Playing Google TTS...");
        }
        
        instance.player.playWAV(wav_data, wav_size);
        
        // Wait for playback (estimate duration)
        int duration_ms = 3000; // 3 seconds for Google TTS
        delay(duration_ms + 500); // Extra buffer
        
        free(wav_data);
    } else {
        Serial.printf("Failed to get Google TTS for: %s\n", text);
        delay(1000);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "Google TTS Complete");
    }
}

static void run_tts_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test with Google TTS
    speak_text_google(phrase);
    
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
    Serial.println("=== T-Watch S3 Google TTS Demo ===");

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

    // Initialize Google TTS
    Serial.println("Initializing Google TTS...");
    tts.begin();
    Serial.println("Google TTS initialized successfully");

    // Create UI
    Serial.println("Creating Google TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "Google TTS Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Waiting for first test...");
    lv_obj_align(result_label, LV_ALIGN_CENTER, 0, 0);
    
    Serial.println("Google TTS demo screen created successfully");
    Serial.println("Starting automatic Google TTS tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

void loop()
{
    lv_task_handler();
    
    // Only run tests if WiFi is connected
    if (WiFi.status() == WL_CONNECTED) {
        // Run tests automatically every 15 seconds (longer for network requests)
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