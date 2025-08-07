/*
 * Arduino Modo ElevenLabs Integration
 * Text-to-Speech using ElevenLabs API
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <driver/i2s.h>
#include "config.h"

// Global variables
WiFiClient client;
HTTPClient http;

// Audio buffer
uint8_t audioBuffer[1024];

void setup() {
  Serial.begin(115200);
  Serial.println("Arduino Modo ElevenLabs Integration");
  
  // Initialize I2S
  initI2S();
  
  // Connect to WiFi
  connectToWiFi();
  
  Serial.println("Setup complete!");
}

void loop() {
  // Example: Convert text to speech every 10 seconds
  static unsigned long lastTTS = 0;
  if (millis() - lastTTS > 10000) {
    textToSpeech("Hello from Arduino Modo! This is a test of ElevenLabs text to speech integration.");
    lastTTS = millis();
  }
  
  delay(100);
}

void initI2S() {
  Serial.println("Initializing I2S...");
  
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
  
  Serial.println("I2S initialized successfully");
}

void connectToWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.println("WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void textToSpeech(const String& text) {
  Serial.println("Converting text to speech: " + text);
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected!");
    return;
  }
  
  // Prepare the API request
  String url = String(ELEVENLABS_API_URL) + ELEVENLABS_VOICE_ID;
  
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
  
  // Create JSON payload
  DynamicJsonDocument doc(1024);
  doc["text"] = text;
  doc["model_id"] = "eleven_multilingual_v2";
  doc["output_format"] = "mp3_44100_128";
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.println("Sending request to ElevenLabs API...");
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode > 0) {
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    
    if (httpResponseCode == 200) {
      // Get the audio data
      int contentLength = http.getSize();
      Serial.print("Audio data size: ");
      Serial.println(contentLength);
      
      // Read and play audio data
      WiFiClient *stream = http.getStreamPtr();
      playAudioStream(stream, contentLength);
      
    } else {
      Serial.print("Error response: ");
      Serial.println(http.getString());
    }
  } else {
    Serial.print("Error on HTTP request: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}

void playAudioStream(WiFiClient *stream, int contentLength) {
  Serial.println("Playing audio...");
  
  int bytesRead = 0;
  int totalBytesRead = 0;
  
  while (totalBytesRead < contentLength) {
    bytesRead = stream->readBytes(audioBuffer, sizeof(audioBuffer));
    
    if (bytesRead > 0) {
      // Write audio data to I2S
      size_t bytesWritten = 0;
      i2s_write(I2S_NUM_0, audioBuffer, bytesRead, &bytesWritten, portMAX_DELAY);
      
      totalBytesRead += bytesRead;
      Serial.print(".");
    }
  }
  
  Serial.println();
  Serial.println("Audio playback complete!");
}

// Utility function to list available voices
void listVoices() {
  Serial.println("Fetching available voices...");
  
  http.begin(client, "https://api.elevenlabs.io/v1/voices");
  http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
  
  int httpResponseCode = http.GET();
  
  if (httpResponseCode == 200) {
    String response = http.getString();
    Serial.println("Available voices:");
    Serial.println(response);
  } else {
    Serial.print("Error fetching voices: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}
