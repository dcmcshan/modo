/*
 * Simple STT & SFX Demo
 * Speech-to-Text simulation and Sound Effects without TTS
 * 
 * This demo shows:
 * 1. STT: Simulated voice command recognition
 * 2. SFX: Car sound effects playback
 * 
 * No TTS to avoid HTTP connection issues
 */

#include <WiFi.h>
#include <driver/i2s.h>
#include "../config.h"
#include "../car_sounds/car_sounds_index.h"

// Global variables
uint8_t audioBuffer[1024];

// Demo states
enum DemoState {
  WAITING_FOR_COMMAND,
  PROCESSING_STT,
  PLAYING_SFX
};

DemoState currentState = WAITING_FOR_COMMAND;

// Voice command simulation
const char* voiceCommands[] = {
  "hello",
  "play horn",
  "start engine", 
  "accelerate",
  "brake",
  "backup",
  "goodbye"
};

const int commandCount = 7;

void setup() {
  Serial.begin(115200);
  Serial.println("=== Simple STT & SFX Demo ===");
  Serial.println("This demo simulates voice commands and plays sound effects");
  
  // Initialize I2S
  initI2S();
  
  // Connect to WiFi (for future use)
  connectToWiFi();
  
  // Initial greeting
  Serial.println("\nDemo ready! Simulating voice commands...");
  delay(1000);
  
  Serial.println("🎤 Hello! I'm your voice assistant. I can play car sounds and respond to your commands.");
}

void loop() {
  static unsigned long lastCommandTime = 0;
  static int currentCommandIndex = 0;
  
  // Simulate voice commands every 8 seconds
  if (millis() - lastCommandTime > 8000) {
    if (currentCommandIndex < commandCount) {
      simulateVoiceCommand(voiceCommands[currentCommandIndex]);
      currentCommandIndex++;
    } else {
      // Reset and start over
      currentCommandIndex = 0;
      Serial.println("🔄 Starting demo again. Available commands: hello, play horn, start engine, accelerate, brake, backup, and goodbye.");
    }
    lastCommandTime = millis();
  }
  
  delay(100);
}

void simulateVoiceCommand(const char* command) {
  Serial.print("🎤 Voice Command Detected: ");
  Serial.println(command);
  
  currentState = PROCESSING_STT;
  
  // Process the command
  String response = processCommand(command);
  
  // Display response
  if (response.length() > 0) {
    Serial.print("📝 Response: ");
    Serial.println(response);
  }
}

String processCommand(const char* command) {
  String response = "";
  
  if (strcmp(command, "hello") == 0) {
    response = "Hello there! How can I help you today?";
  }
  else if (strcmp(command, "play horn") == 0) {
    response = "Playing car horn sound!";
    playCarSound("horn");
  }
  else if (strcmp(command, "start engine") == 0) {
    response = "Starting the engine!";
    playCarSound("engine_start");
  }
  else if (strcmp(command, "accelerate") == 0) {
    response = "Accelerating!";
    playCarSound("acceleration");
  }
  else if (strcmp(command, "brake") == 0) {
    response = "Applying brakes!";
    playCarSound("braking");
  }
  else if (strcmp(command, "backup") == 0) {
    response = "Backing up!";
    playCarSound("backup");
  }
  else if (strcmp(command, "goodbye") == 0) {
    response = "Goodbye! Have a great day!";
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
      // Play the sound
      size_t bytesWritten = 0;
      int samplesPlayed = 0;
      const int16_t* soundData = car_sounds[i].data;
      unsigned int soundLength = car_sounds[i].length;
      
      while (samplesPlayed < soundLength) {
        int samplesToWrite = min(512, (int)(soundLength - samplesPlayed));
        i2s_write(I2S_NUM_0, &soundData[samplesPlayed], samplesToWrite * 2, &bytesWritten, portMAX_DELAY);
        samplesPlayed += samplesToWrite;
      }
      
      Serial.println("✅ SFX playback complete!");
      break;
    }
  }
  
  currentState = WAITING_FOR_COMMAND;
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
  
  Serial.println("✅ I2S initialized successfully");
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
  Serial.println("✅ WiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}
