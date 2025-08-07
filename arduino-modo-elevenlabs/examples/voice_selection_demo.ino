/*
 * Voice Selection Demo
 * Demonstrates using different ElevenLabs voices
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <driver/i2s.h>
#include "../config.h"

WiFiClient client;
HTTPClient http;

// Popular ElevenLabs voice IDs
const char* VOICES[] = {
  "21m00Tcm4TlvDq8ikWAM", // Rachel
  "AZnzlk1XvdvUeBnXmlld", // Domi
  "EXAVITQu4vr4xnSDxMaL", // Bella
  "VR6AewLTigWG4xSOukaG", // Arnold
  "pNInz6obpgDQGcFmaJgB"  // Adam
};

const char* VOICE_NAMES[] = {
  "Rachel",
  "Domi", 
  "Bella",
  "Arnold",
  "Adam"
};

const int NUM_VOICES = 5;
int currentVoice = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("Voice Selection Demo");
  
  // Connect to WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  
  // Initialize I2S
  initI2S();
  
  Serial.println("Setup complete!");
}

void loop() {
  static unsigned long lastTTS = 0;
  if (millis() - lastTTS > 15000) { // Every 15 seconds
    String message = "Hello! I am " + String(VOICE_NAMES[currentVoice]) + ". This is a voice demonstration.";
    textToSpeech(message, VOICES[currentVoice]);
    
    currentVoice = (currentVoice + 1) % NUM_VOICES;
    lastTTS = millis();
  }
  
  delay(100);
}

void initI2S() {
  const i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = AUDIO_SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 1024,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  
  const i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK_PIN,
    .ws_io_num = I2S_LRC_PIN,
    .data_out_num = I2S_DOUT_PIN,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
}

void textToSpeech(const String& text, const char* voiceId) {
  Serial.print("Using voice: ");
  Serial.println(voiceId);
  
  String url = String(ELEVENLABS_API_URL) + voiceId;
  
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
  
  DynamicJsonDocument doc(1024);
  doc["text"] = text;
  doc["model_id"] = "eleven_multilingual_v2";
  doc["output_format"] = "mp3_44100_128";
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode == 200) {
    Serial.println("Audio received, playing...");
    playAudio(http.getStreamPtr(), http.getSize());
  } else {
    Serial.print("Error: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}

void playAudio(WiFiClient *stream, int contentLength) {
  uint8_t buffer[1024];
  int bytesRead = 0;
  int totalBytesRead = 0;
  
  while (totalBytesRead < contentLength) {
    bytesRead = stream->readBytes(buffer, sizeof(buffer));
    if (bytesRead > 0) {
      size_t bytesWritten = 0;
      i2s_write(I2S_NUM_0, buffer, bytesRead, &bytesWritten, portMAX_DELAY);
      totalBytesRead += bytesRead;
    }
  }
  
  Serial.println("Audio playback complete!");
}
