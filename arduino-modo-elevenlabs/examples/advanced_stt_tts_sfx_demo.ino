/*
 * Advanced STT, TTS & SFX Demo
 * Real microphone input for Speech-to-Text, Text-to-Speech, and Sound Effects
 * 
 * This demo shows:
 * 1. STT: Real microphone recording and speech recognition simulation
 * 2. TTS: Text-to-speech responses using ElevenLabs API
 * 3. SFX: Car sound effects playback
 * 
 * Requirements:
 * - LilyGoLib library
 * - LV_Helper library
 * - WiFi connection for ElevenLabs API
 */

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "../config.h"
#include "../car_sounds/car_sounds_index.h"

// Global variables
WiFiClient client;
HTTPClient http;
uint8_t *wav_buffer;
size_t wav_size;

// Demo states
enum DemoState {
  WAITING_FOR_COMMAND,
  RECORDING_AUDIO,
  PROCESSING_STT,
  PLAYING_TTS,
  PLAYING_SFX
};

DemoState currentState = WAITING_FOR_COMMAND;

// Voice command patterns (simulated recognition)
const char* voiceCommands[] = {
  "hello",
  "play horn",
  "start engine", 
  "accelerate",
  "brake",
  "backup",
  "goodbye",
  "help"
};

const int commandCount = 8;

// UI elements
lv_obj_t *statusLabel;
lv_obj_t *commandLabel;
lv_obj_t *responseLabel;

void setup() {
  Serial.begin(115200);
  Serial.println("=== Advanced STT, TTS & SFX Demo ===");
  
  // Initialize LilyGo device
  instance.begin();
  beginLvglHelper(instance);
  
  // Initialize microphone
  instance.mic.begin();
  
  // Create UI
  createUI();
  
  // Connect to WiFi
  connectToWiFi();
  
  // Initial greeting
  updateStatus("Ready! Tap screen to start recording");
  textToSpeech("Hello! I'm your voice assistant. Tap the screen to record your voice command.");
}

void loop() {
  lv_task_handler();
  
  // Handle touch input
  if (instance.touch.isTouched()) {
    if (currentState == WAITING_FOR_COMMAND) {
      startRecording();
    }
  }
  
  delay(50);
}

void createUI() {
  // Create status label
  statusLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(statusLabel, "Initializing...");
  lv_obj_align(statusLabel, LV_ALIGN_TOP_MID, 0, 20);
  
  // Create command label
  commandLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(commandLabel, "Command: None");
  lv_obj_align(commandLabel, LV_ALIGN_CENTER, 0, -20);
  
  // Create response label
  responseLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(responseLabel, "Response: None");
  lv_obj_align(responseLabel, LV_ALIGN_CENTER, 0, 20);
  
  // Create instruction label
  lv_obj_t *instructionLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(instructionLabel, "Tap screen to record voice command");
  lv_obj_align(instructionLabel, LV_ALIGN_BOTTOM_MID, 0, -20);
}

void updateStatus(const char* status) {
  lv_label_set_text(statusLabel, status);
  Serial.println(status);
}

void updateCommand(const char* command) {
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "Command: %s", command);
  lv_label_set_text(commandLabel, buffer);
}

void updateResponse(const char* response) {
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "Response: %s", response);
  lv_label_set_text(responseLabel, buffer);
}

void startRecording() {
  currentState = RECORDING_AUDIO;
  updateStatus("Recording... Speak now!");
  
  // Countdown
  for (int i = 3; i > 0; i--) {
    char countdown[50];
    snprintf(countdown, sizeof(countdown), "Recording in %d...", i);
    updateStatus(countdown);
    lv_task_handler();
    delay(1000);
  }
  
  updateStatus("RECORDING NOW - SPEAK!");
  lv_task_handler();
  
  // Record 3 seconds of audio
  wav_buffer = instance.mic.recordWAV(3, &wav_size);
  
  if (wav_buffer && wav_size > 0) {
    updateStatus("Processing audio...");
    processAudioInput();
  } else {
    updateStatus("Recording failed!");
    currentState = WAITING_FOR_COMMAND;
  }
}

void processAudioInput() {
  currentState = PROCESSING_STT;
  
  // Simulate speech recognition by analyzing audio characteristics
  String recognizedCommand = simulateSpeechRecognition();
  
  updateCommand(recognizedCommand.c_str());
  
  // Process the command
  String response = processCommand(recognizedCommand);
  updateResponse(response.c_str());
  
  // Respond with TTS
  if (response.length() > 0) {
    currentState = PLAYING_TTS;
    textToSpeech(response);
  }
  
  currentState = WAITING_FOR_COMMAND;
  updateStatus("Ready! Tap screen to record again");
}

String simulateSpeechRecognition() {
  // This is a simplified simulation of speech recognition
  // In a real implementation, you would send the audio to a speech recognition service
  
  // Analyze audio characteristics to simulate recognition
  int audioLevel = analyzeAudioLevel();
  
  // Simple pattern matching based on audio characteristics
  if (audioLevel < 1000) {
    return "hello";
  } else if (audioLevel < 2000) {
    return "play horn";
  } else if (audioLevel < 3000) {
    return "start engine";
  } else if (audioLevel < 4000) {
    return "accelerate";
  } else if (audioLevel < 5000) {
    return "brake";
  } else if (audioLevel < 6000) {
    return "backup";
  } else if (audioLevel < 7000) {
    return "goodbye";
  } else {
    return "help";
  }
}

int analyzeAudioLevel() {
  // Simple audio level analysis
  if (!wav_buffer || wav_size == 0) return 0;
  
  int totalLevel = 0;
  int16_t* samples = (int16_t*)wav_buffer;
  int sampleCount = wav_size / 2; // 16-bit samples
  
  // Skip WAV header (first 44 bytes)
  int headerSamples = 22;
  samples += headerSamples;
  sampleCount -= headerSamples;
  
  // Calculate average amplitude
  for (int i = 0; i < min(sampleCount, 1000); i++) {
    totalLevel += abs(samples[i]);
  }
  
  return totalLevel / min(sampleCount, 1000);
}

String processCommand(const String& command) {
  String response = "";
  
  if (command == "hello") {
    response = "Hello there! How can I help you today?";
  }
  else if (command == "play horn") {
    response = "Playing car horn sound!";
    playCarSound("horn");
  }
  else if (command == "start engine") {
    response = "Starting the engine!";
    playCarSound("engine_start");
  }
  else if (command == "accelerate") {
    response = "Accelerating!";
    playCarSound("acceleration");
  }
  else if (command == "brake") {
    response = "Applying brakes!";
    playCarSound("braking");
  }
  else if (command == "backup") {
    response = "Backing up!";
    playCarSound("backup");
  }
  else if (command == "goodbye") {
    response = "Goodbye! Have a great day!";
  }
  else if (command == "help") {
    response = "Available commands: hello, play horn, start engine, accelerate, brake, backup, and goodbye.";
  }
  else {
    response = "I didn't understand that command. Please try again.";
  }
  
  return response;
}

void playCarSound(const char* soundName) {
  Serial.print("🔊 Playing SFX: ");
  Serial.println(soundName);
  
  currentState = PLAYING_SFX;
  
  // Find the sound in our car sounds array
  for (int i = 0; i < car_sounds_count; i++) {
    if (strcmp(car_sounds[i].name, soundName) == 0) {
      // Play the sound using the device's audio system
      instance.player.playWAV((uint8_t*)car_sounds[i].data, car_sounds[i].length * 2);
      
      Serial.println("SFX playback complete!");
      break;
    }
  }
  
  currentState = WAITING_FOR_COMMAND;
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
  Serial.print("🗣️ TTS: ");
  Serial.println(text);
  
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
  
  currentState = WAITING_FOR_COMMAND;
}

void playAudioStream(WiFiClient *stream, int contentLength) {
  Serial.println("Playing TTS audio...");
  
  // Create a buffer for the audio data
  uint8_t* audioBuffer = (uint8_t*)malloc(contentLength);
  if (!audioBuffer) {
    Serial.println("Failed to allocate audio buffer!");
    return;
  }
  
  // Read all audio data
  int bytesRead = stream->readBytes(audioBuffer, contentLength);
  
  if (bytesRead == contentLength) {
    // Play the audio using the device's player
    instance.player.playWAV(audioBuffer, contentLength);
    Serial.println("TTS audio playback complete!");
  } else {
    Serial.println("Failed to read complete audio data!");
  }
  
  free(audioBuffer);
}
