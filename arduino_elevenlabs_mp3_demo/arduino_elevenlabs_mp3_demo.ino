/*
  Arduino ElevenLabs MP3 TTS Demo for T-Watch S3
  Uses the internal MP3 decoder from LilyGoLib
  Based on the working hello WAV demo pattern
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <mp3dec.h>

// WiFi Configuration
const char* ssid = "The Chateau";
const char* password = "thechateau";

// ElevenLabs Configuration
const char* elevenlabs_api_key = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590";
const char* voice_id = "21m00Tcm4TlvDq8ikWAM"; // Rachel voice (good quality)

// ElevenLabs API endpoint
const char* elevenlabs_url = "https://api.elevenlabs.io/v1/text-to-speech/";

// MP3 decoder variables
#define MAX_NCHAN 2
#define MAX_NGRAN 2
#define MAX_NSAMP 576

static void event_handler(lv_event_t *e)
{
    Serial.println("Generating TTS with ElevenLabs...");
    
    // Test with a simple message
    const char* text_to_speak = "Hello from ElevenLabs! This is natural sounding speech.";
    
    // Generate speech
    uint8_t* audio_data = NULL;
    size_t audio_size = 0;
    
    if (generate_elevenlabs_speech(text_to_speak, &audio_data, &audio_size)) {
        Serial.println("TTS generated successfully, playing MP3 audio...");
        
        // Play the MP3 using the internal decoder
        play_mp3_audio(audio_data, audio_size);
        
        // Free the allocated memory
        free(audio_data);
        
        Serial.println("TTS playback started");
    } else {
        Serial.println("Failed to generate TTS");
    }
}

bool play_mp3_audio(uint8_t* src, size_t src_len) {
    Serial.println("Starting MP3 playback...");
    
    int16_t outBuf[MAX_NCHAN * MAX_NGRAN * MAX_NSAMP];
    uint8_t *readPtr = NULL;
    int bytesAvailable = 0, err = 0, offset = 0;
    MP3FrameInfo frameInfo;
    HMP3Decoder decoder = NULL;
    bool codec_begin = false;

    bytesAvailable = src_len;
    readPtr = src;

    decoder = MP3InitDecoder();
    if (decoder == NULL) {
        Serial.println("Could not allocate MP3 decoder");
        return false;
    }
    
    Serial.println("MP3 decoder initialized, starting playback...");
    
    // Turn on audio power
    instance.powerControl(POWER_SPEAK, true);
    
    do {
        offset = MP3FindSyncWord(readPtr, bytesAvailable);
        if (offset < 0) {
            Serial.println("No MP3 sync word found, ending playback");
            break;
        }
        readPtr += offset;
        bytesAvailable -= offset;
        
        err = MP3Decode(decoder, &readPtr, &bytesAvailable, outBuf, 0);
        if (err) {
            Serial.printf("MP3 Decode ERROR: %d\n", err);
            MP3FreeDecoder(decoder);
            return false;
        } else {
            MP3GetLastFrameInfo(decoder, &frameInfo);
            
            if (!codec_begin) {
                codec_begin = true;
                Serial.printf("MP3 Info: rate:%d bits:%d ch:%d\n", 
                            frameInfo.samprate, frameInfo.bitsPerSample, frameInfo.nChans);
                
                // Configure I2S for MP3 playback
                instance.player.configureTX(frameInfo.samprate, frameInfo.bitsPerSample, 
                                          (i2s_channel_t)frameInfo.nChans);
                Serial.println("I2S configured for MP3 playback");
            }

            // Write decoded audio to I2S
            size_t bytes_to_write = (frameInfo.bitsPerSample / 8) * frameInfo.outputSamps;
            instance.player.write((uint8_t *)outBuf, bytes_to_write);
        }

    } while (bytesAvailable > 0);

    MP3FreeDecoder(decoder);
    Serial.println("MP3 playback complete");
    return true;
}

bool generate_elevenlabs_speech(const char* text, uint8_t** audio_data, size_t* audio_size) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected!");
        return false;
    }
    
    HTTPClient http;
    http.begin(String(elevenlabs_url) + voice_id);
    
    // Set headers - request MP3 format
    http.addHeader("Content-Type", "application/json");
    http.addHeader("xi-api-key", elevenlabs_api_key);
    http.addHeader("Accept", "audio/mpeg"); // Request MP3 format
    
    // Create JSON payload
    DynamicJsonDocument doc(1024);
    doc["text"] = text;
    doc["model_id"] = "eleven_monolingual_v1";
    doc["voice_settings"]["stability"] = 0.5;
    doc["voice_settings"]["similarity_boost"] = 0.5;
    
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
            Serial.println("Downloaded " + String(totalBytesRead) + " bytes of MP3 audio");
            
            // Debug: Check if it looks like MP3 data
            if (totalBytesRead > 10) {
                Serial.print("First 10 bytes: ");
                for (int i = 0; i < 10; i++) {
                    Serial.printf("%02X ", (*audio_data)[i]);
                }
                Serial.println();
                
                // Check for MP3 ID3 header
                if ((*audio_data)[0] == 'I' && (*audio_data)[1] == 'D' && (*audio_data)[2] == '3') {
                    Serial.println("✓ Valid MP3 ID3 header detected");
                } else {
                    Serial.println("✗ No ID3 header - may be raw MP3 data");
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
    Serial.println("=== T-Watch S3 ElevenLabs MP3 TTS Demo ===");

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
    lv_label_set_text(label1, "ElevenLabs MP3 TTS Test");
    lv_obj_center(label1);

    lv_obj_t *btn1 = lv_button_create(lv_screen_active());
    lv_obj_add_event_cb(btn1, event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

    lv_obj_t *label = lv_label_create(btn1);
    lv_label_set_text(label, "Generate MP3 TTS");
    lv_obj_center(label);

    // Create input device group
    lv_group_t *group = lv_group_create();
    lv_set_default_group(group);
    lv_group_add_obj(lv_group_get_default(), btn1);
    
    Serial.println("ElevenLabs MP3 TTS demo ready - tap the button to generate speech!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 