/*
 * Voice Manager Utility
 * Helper functions for managing ElevenLabs voices
 */

#ifndef VOICE_MANAGER_H
#define VOICE_MANAGER_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Popular ElevenLabs voice IDs
struct Voice {
  const char* id;
  const char* name;
  const char* description;
};

// Predefined voices
const Voice POPULAR_VOICES[] = {
  {"21m00Tcm4TlvDq8ikWAM", "Rachel", "Professional female voice"},
  {"AZnzlk1XvdvUeBnXmlld", "Domi", "Strong female voice"},
  {"EXAVITQu4vr4xnSDxMaL", "Bella", "Soft female voice"},
  {"VR6AewLTigWG4xSOukaG", "Arnold", "Strong male voice"},
  {"pNInz6obpgDQGcFmaJgB", "Adam", "Professional male voice"},
  {"ThT5KcBeYPX3keUQqHPh", "Sam", "Casual male voice"},
  {"yoZ06aMxZJJ28mfd3POQ", "Josh", "Young male voice"},
  {"VR6AewLTigWG4xSOukaG", "Arnold", "Strong male voice"},
  {"t0jbNlBVZ17f02VDIeMI", "Callum", "British male voice"},
  {"XB0fDUnXU5powFXDhCwa", "Fin", "Young male voice"}
};

const int NUM_POPULAR_VOICES = sizeof(POPULAR_VOICES) / sizeof(POPULAR_VOICES[0]);

class VoiceManager {
private:
  const char* apiKey;
  WiFiClient client;
  HTTPClient http;

public:
  VoiceManager(const char* key) : apiKey(key) {}
  
  // Get voice by index
  const Voice* getVoice(int index) {
    if (index >= 0 && index < NUM_POPULAR_VOICES) {
      return &POPULAR_VOICES[index];
    }
    return nullptr;
  }
  
  // Get voice by name
  const Voice* getVoiceByName(const char* name) {
    for (int i = 0; i < NUM_POPULAR_VOICES; i++) {
      if (strcmp(POPULAR_VOICES[i].name, name) == 0) {
        return &POPULAR_VOICES[i];
      }
    }
    return nullptr;
  }
  
  // List all available voices
  void listVoices() {
    Serial.println("Available voices:");
    for (int i = 0; i < NUM_POPULAR_VOICES; i++) {
      Serial.printf("%d: %s (%s) - %s\n", 
                   i, 
                   POPULAR_VOICES[i].name, 
                   POPULAR_VOICES[i].id,
                   POPULAR_VOICES[i].description);
    }
  }
  
  // Fetch available voices from ElevenLabs API
  void fetchAvailableVoices() {
    Serial.println("Fetching voices from ElevenLabs API...");
    
    http.begin(client, "https://api.elevenlabs.io/v1/voices");
    http.addHeader("xi-api-key", apiKey);
    
    int httpResponseCode = http.GET();
    
    if (httpResponseCode == 200) {
      String response = http.getString();
      Serial.println("Available voices from API:");
      Serial.println(response);
    } else {
      Serial.print("Error fetching voices: ");
      Serial.println(httpResponseCode);
    }
    
    http.end();
  }
  
  // Get voice settings
  void getVoiceSettings(const char* voiceId) {
    String url = "https://api.elevenlabs.io/v1/voices/" + String(voiceId);
    
    http.begin(client, url);
    http.addHeader("xi-api-key", apiKey);
    
    int httpResponseCode = http.GET();
    
    if (httpResponseCode == 200) {
      String response = http.getString();
      Serial.println("Voice settings:");
      Serial.println(response);
    } else {
      Serial.print("Error getting voice settings: ");
      Serial.println(httpResponseCode);
    }
    
    http.end();
  }
};

#endif
