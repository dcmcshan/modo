/*
 * STT Process Demo
 * Shows the Speech-to-Text process with detailed serial output
 * 
 * This demo demonstrates:
 * 1. STT: Simulated speech recognition with clear process steps
 * 2. SFX: Car sound effects playback
 * 3. Serial Output: Detailed STT process visualization
 */

#include <WiFi.h>
#include <driver/i2s.h>
#include "../config.h"
#include "../car_sounds/car_sounds_index.h"

// Global variables
uint8_t audioBuffer[1024];

// Demo states
enum DemoState {
  WAITING_FOR_SPEECH,
  LISTENING,
  PROCESSING_AUDIO,
  RECOGNIZING_SPEECH,
  EXECUTING_COMMAND,
  PLAYING_SFX
};

DemoState currentState = WAITING_FOR_SPEECH;

// Voice command simulation with confidence levels
struct VoiceCommand {
  const char* command;
  const char* displayText;
  int confidence;
  const char* audioFeatures;
};

VoiceCommand voiceCommands[] = {
  {"hello", "Hello", 95, "Clear greeting, good volume"},
  {"play horn", "Play Horn", 87, "Two words, distinct sounds"},
  {"start engine", "Start Engine", 92, "Two words, engine context"},
  {"accelerate", "Accelerate", 89, "Single word, action verb"},
  {"brake", "Brake", 94, "Single word, clear pronunciation"},
  {"backup", "Backup", 91, "Single word, driving context"},
  {"goodbye", "Goodbye", 96, "Clear farewell, good volume"}
};

const int commandCount = 7;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== STT Process Demo ===");
  Serial.println("This demo shows the complete STT workflow");
  Serial.println("Press any key to simulate voice recognition");
  Serial.println("==========================================\n");
  
  // Initialize I2S
  initI2S();
  
  // Connect to WiFi
  connectToWiFi();
  
  // Initial greeting
  Serial.println("🎤 STT Demo ready! Press any key to simulate voice recognition");
  Serial.println("Available commands: hello, play horn, start engine, accelerate, brake, backup, goodbye\n");
}

void loop() {
  // Check for serial input to trigger STT simulation
  if (Serial.available()) {
    Serial.read(); // Clear the input
    startSTTProcess();
  }
  
  delay(100);
}

void startSTTProcess() {
  static int currentCommandIndex = 0;
  
  // Cycle through commands
  VoiceCommand cmd = voiceCommands[currentCommandIndex];
  currentCommandIndex = (currentCommandIndex + 1) % commandCount;
  
  Serial.println("🔴 ===== STT PROCESS START =====");
  
  // Step 1: Listening
  currentState = LISTENING;
  Serial.println("🎤 STEP 1: LISTENING");
  Serial.println("   - Microphone activated");
  Serial.println("   - Audio capture started");
  Serial.println("   - Background noise filtering");
  delay(1000);
  
  // Step 2: Processing Audio
  currentState = PROCESSING_AUDIO;
  Serial.println("\n🎵 STEP 2: PROCESSING AUDIO");
  Serial.println("   - Converting analog to digital");
  Serial.println("   - Applying noise reduction");
  Serial.println("   - Normalizing audio levels");
  Serial.print("   - Audio features detected: ");
  Serial.println(cmd.audioFeatures);
  delay(1000);
  
  // Step 3: Recognizing Speech
  currentState = RECOGNIZING_SPEECH;
  Serial.println("\n🧠 STEP 3: RECOGNIZING SPEECH");
  Serial.println("   - Extracting phonemes");
  Serial.println("   - Pattern matching");
  Serial.println("   - Language model processing");
  Serial.println("   - Confidence calculation...");
  delay(1000);
  
  // Step 4: Command Recognition Complete
  currentState = EXECUTING_COMMAND;
  Serial.println("\n✅ STEP 4: COMMAND RECOGNIZED");
  Serial.print("   - Detected command: ");
  Serial.println(cmd.displayText);
  Serial.print("   - Confidence level: ");
  Serial.print(cmd.confidence);
  Serial.println("%");
  Serial.print("   - Raw text: \"");
  Serial.print(cmd.command);
  Serial.println("\"");
  delay(500);
  
  // Step 5: Execute Command
  Serial.println("\n⚡ STEP 5: EXECUTING COMMAND");
  String response = processCommand(cmd.command);
  Serial.print("   - Response: ");
  Serial.println(response);
  delay(1000);
  
  // Step 6: Play SFX if applicable
  if (response.indexOf("Playing") != -1 || response.indexOf("Starting") != -1 || 
      response.indexOf("Accelerating") != -1 || response.indexOf("Applying") != -1 || 
      response.indexOf("Backing") != -1) {
    currentState = PLAYING_SFX;
    Serial.println("\n🔊 STEP 6: PLAYING SOUND EFFECT");
    Serial.println("   - Audio output initiated");
    Serial.println("   - I2S stream active");
    delay(500);
  }
  
  // Return to waiting state
  currentState = WAITING_FOR_SPEECH;
  Serial.println("\n🟢 ===== STT PROCESS COMPLETE =====");
  Serial.println("Ready for next command. Press any key to continue...\n");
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
  Serial.print("   - Loading sound: ");
  Serial.println(soundName);
  
  // Find the sound in our car sounds array
  for (int i = 0; i < car_sounds_count; i++) {
    if (strcmp(car_sounds[i].name, soundName) == 0) {
      Serial.print("   - Playing ");
      Serial.print(car_sounds[i].length);
      Serial.println(" samples");
      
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
      
      Serial.println("   - ✅ Sound playback complete!");
      break;
    }
  }
}

void initI2S() {
  Serial.println("🔧 Initializing I2S audio system...");
  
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
  
  Serial.println("✅ I2S audio system ready");
}

void connectToWiFi() {
  Serial.print("📡 Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.println("✅ WiFi connected!");
  Serial.print("🌐 IP address: ");
  Serial.println(WiFi.localIP());
}
