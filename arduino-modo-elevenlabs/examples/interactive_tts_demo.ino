/*
 * Interactive TTS Demo
 * Converts text from Serial Monitor to speech
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <driver/i2s.h>
#include "../config.h"

WiFiClient client;
HTTPClient http;

String inputBuffer = "";

void setup() {
  Serial.begin(115200);
  Serial.println("Interactive TTS Demo");
  Serial.println("Type text and press Enter to convert to speech");
  
  // Connect to WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  
  // Initialize I2S
  initI2S();
  
  Serial.println("Ready! Type your message:");
}

void loop() {
  // Read serial input
  while (Serial.available()) {
    char c = Serial.read();
    
    if (c == '\n' || c == '\r') {
      if (inputBuffer.length() > 0) {
        Serial.print("Converting to speech: ");
        Serial.println(inputBuffer);
        
        textToSpeech(inputBuffer);
        inputBuffer = "";
      }
    } else {
      inputBuffer += c;
    }
  }
  
  delay(10);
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

void textToSpeech(const String& text) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected!");
    return;
  }
  
  String url = String(ELEVENLABS_API_URL) + ELEVENLABS_VOICE_ID;
  
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
  
  DynamicJsonDocument doc(1024);
  doc["text"] = text;
  doc["model_id"] = "eleven_multilingual_v2";
  doc["output_format"] = "mp3_44100_128";
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.println("Sending request to ElevenLabs...");
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode == 200) {
    Serial.println("Audio received, playing...");
    playAudio(http.getStreamPtr(), http.getSize());
    Serial.println("Ready for next input:");
  } else {
    Serial.print("Error: ");
    Serial.println(httpResponseCode);
    Serial.println("Ready for next input:");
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
