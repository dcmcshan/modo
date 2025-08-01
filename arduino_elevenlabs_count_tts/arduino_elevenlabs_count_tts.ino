/*
  ElevenLabs TTS Count Demo for T-Watch S3
  Uses ElevenLabs API to generate speech for counting numbers
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <mp3dec.h>
#include "config.h"

// ElevenLabs API URL
const char* elevenlabs_url = "https://api.elevenlabs.io/v1/text-to-speech/";

// MP3 decoder variables
#define MAX_NCHAN 2
#define MAX_NGRAN 2
#define MAX_NSAMP 576

// Counter for counting up
int counter = 0;

// Audio buffer for TTS response
uint8_t* tts_audio_buffer = NULL;
size_t tts_audio_size = 0;

// Touch event handler - counts up and generates TTS
static void touch_event_handler(lv_event_t *e)
{
    counter++;
    Serial.printf("=== Touch detected - Count: %d - Generating TTS ===\n", counter);
    
    // Update the counter display
    lv_obj_t *counter_label = lv_obj_get_child(lv_screen_active(), 1);
    char count_text[32];
    snprintf(count_text, sizeof(count_text), "Count: %d", counter);
    lv_label_set_text(counter_label, count_text);
    
    // Generate TTS for the count
    if (generate_tts_for_number(counter)) {
        // Play the generated TTS audio
        play_mp3_at_max_volume(tts_audio_buffer, tts_audio_size);
    }
}

bool generate_tts_for_number(int number) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected!");
        return false;
    }
    
    Serial.printf("Generating TTS for number: %d\n", number);
    
    HTTPClient http;
    http.begin(elevenlabs_url + String(ELEVENLABS_VOICE_ID));
    http.addHeader("Content-Type", "application/json");
    http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
    
    // Create JSON payload
    StaticJsonDocument<512> doc;
    doc["text"] = String(number);
    doc["model_id"] = "eleven_monolingual_v1";
    doc["voice_settings"]["stability"] = 0.5;
    doc["voice_settings"]["similarity_boost"] = 0.5;
    
    String jsonString;
    serializeJson(doc, jsonString);
    
    Serial.println("Sending TTS request...");
    int httpResponseCode = http.POST(jsonString);
    
    if (httpResponseCode == 200) {
        Serial.println("TTS request successful!");
        
        // Get the audio data
        int contentLength = http.getSize();
        Serial.printf("Audio size: %d bytes\n", contentLength);
        
        // Free previous buffer if exists
        if (tts_audio_buffer != NULL) {
            free(tts_audio_buffer);
        }
        
        // Allocate new buffer
        tts_audio_buffer = (uint8_t*)malloc(contentLength);
        if (tts_audio_buffer == NULL) {
            Serial.println("Failed to allocate audio buffer!");
            http.end();
            return false;
        }
        
        // Read audio data
        WiFiClient* stream = http.getStreamPtr();
        size_t bytesRead = 0;
        while (bytesRead < contentLength) {
            if (stream->available()) {
                tts_audio_buffer[bytesRead] = stream->read();
                bytesRead++;
            }
        }
        
        tts_audio_size = contentLength;
        Serial.printf("Downloaded %d bytes of audio\n", tts_audio_size);
        
        http.end();
        return true;
    } else {
        Serial.printf("TTS request failed! HTTP code: %d\n", httpResponseCode);
        String response = http.getString();
        Serial.println("Response: " + response);
        http.end();
        return false;
    }
}

bool play_mp3_at_max_volume(uint8_t* src, size_t src_len) {
    Serial.println("Starting MP3 playback at maximum volume...");
    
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
    
    // Turn on audio power at maximum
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
                instance.player.configureTX(frameInfo.samprate, (i2s_data_bit_width_t)16, 
                                          (i2s_slot_mode_t)frameInfo.nChans);
                Serial.println("I2S configured for MP3 playback");
            }

            // Amplify the audio for maximum volume
            size_t bytes_to_write = (frameInfo.bitsPerSample / 8) * frameInfo.outputSamps;
            int16_t* amplified_buffer = (int16_t*)outBuf;
            
            // Apply volume boost (amplify by 4x for maximum volume)
            for (int i = 0; i < frameInfo.outputSamps; i++) {
                int32_t sample = amplified_buffer[i];
                sample = sample * 4; // Amplify by 4x
                if (sample > 32767) sample = 32767; // Clip to prevent distortion
                if (sample < -32768) sample = -32768;
                amplified_buffer[i] = (int16_t)sample;
            }

            // Write amplified audio to I2S
            instance.player.write((uint8_t *)amplified_buffer, bytes_to_write);
        }

    } while (bytesAvailable > 0);

    MP3FreeDecoder(decoder);
    Serial.println("MP3 playback complete");
    return true;
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 ElevenLabs TTS Count Demo ===");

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
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int wifi_attempts = 0;
    while (WiFi.status() != WL_CONNECTED && wifi_attempts < 20) {
        delay(500);
        Serial.print(".");
        wifi_attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected!");
        Serial.printf("IP address: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\nWiFi connection failed!");
    }

    // Create simple UI
    lv_obj_t *label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(label1, "Touch to Count with TTS");
    lv_obj_align(label1, LV_ALIGN_TOP_MID, 0, 20);
    
    // Create counter display
    lv_obj_t *counter_label = lv_label_create(lv_screen_active());
    lv_label_set_text(counter_label, "Count: 0");
    lv_obj_align(counter_label, LV_ALIGN_CENTER, 0, 0);
    
    // Create WiFi status display
    lv_obj_t *wifi_label = lv_label_create(lv_screen_active());
    if (WiFi.status() == WL_CONNECTED) {
        lv_label_set_text(wifi_label, "WiFi: Connected");
        lv_obj_set_style_text_color(wifi_label, lv_color_make(0, 255, 0), 0);
    } else {
        lv_label_set_text(wifi_label, "WiFi: Disconnected");
        lv_obj_set_style_text_color(wifi_label, lv_color_make(255, 0, 0), 0);
    }
    lv_obj_align(wifi_label, LV_ALIGN_BOTTOM_MID, 0, -20);
    
    // Create a full-screen transparent button to capture any touch
    lv_obj_t *touch_area = lv_button_create(lv_screen_active());
    lv_obj_set_size(touch_area, LV_PCT(100), LV_PCT(100));
    lv_obj_set_pos(touch_area, 0, 0);
    lv_obj_set_style_bg_opa(touch_area, LV_OPA_0, 0); // Make it transparent
    lv_obj_set_style_border_width(touch_area, 0, 0); // No border
    
    // Add touch event handler
    lv_obj_add_event_cb(touch_area, touch_event_handler, LV_EVENT_CLICKED, NULL);
    
    Serial.println("ElevenLabs TTS count demo ready - touch anywhere to count!");
}

void loop()
{
    lv_task_handler();
    delay(5);
} 