/*
 * STT Simulation Demo with Display
 * Shows the Speech-to-Text process with clear visualization
 * 
 * This demo demonstrates:
 * 1. STT: Simulated speech recognition with clear process steps
 * 2. SFX: Car sound effects playback
 * 3. Display: Shows current STT state and results
 */

#include <WiFi.h>
#include <driver/i2s.h>
#include <LilyGoLib.h>
#include <LV_Helper.h>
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
};

VoiceCommand voiceCommands[] = {
  {"hello", "Hello", 95},
  {"play horn", "Play Horn", 87},
  {"start engine", "Start Engine", 92},
  {"accelerate", "Accelerate", 89},
  {"brake", "Brake", 94},
  {"backup", "Backup", 91},
  {"goodbye", "Goodbye", 96}
};

const int commandCount = 7;

// UI elements
lv_obj_t *statusLabel;
lv_obj_t *sttLabel;
lv_obj_t *confidenceLabel;
lv_obj_t *commandLabel;
lv_obj_t *responseLabel;

void setup() {
  Serial.begin(115200);
  Serial.println("=== STT Simulation Demo with Display ===");
  
  // Initialize LilyGo device
  instance.begin();
  beginLvglHelper(instance);
  
  // Initialize I2S
  initI2S();
  
  // Connect to WiFi
  connectToWiFi();
  
  // Create UI
  createUI();
  
  // Initial greeting
  updateStatus("STT Demo Ready");
  updateSTT("Waiting for speech...");
  updateConfidence(0);
  updateCommand("None");
  updateResponse("Tap screen to start");
  
  Serial.println("🎤 STT Demo ready! Tap screen to simulate voice recognition");
}

void loop() {
  lv_task_handler();
  
  // Handle touch input
  if (instance.touch.read()) {
    if (currentState == WAITING_FOR_SPEECH) {
      startSTTProcess();
    }
  }
  
  delay(50);
}

void createUI() {
  // Create status label
  statusLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(statusLabel, "STT Demo");
  lv_obj_align(statusLabel, LV_ALIGN_TOP_MID, 0, 10);
  lv_obj_set_style_text_font(statusLabel, &lv_font_montserrat_16, 0);
  
  // Create STT process label
  sttLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(sttLabel, "STT: Waiting...");
  lv_obj_align(sttLabel, LV_ALIGN_TOP_MID, 0, 40);
  lv_obj_set_style_text_color(sttLabel, lv_color_hex(0x2196F3), 0);
  
  // Create confidence label
  confidenceLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(confidenceLabel, "Confidence: 0%");
  lv_obj_align(confidenceLabel, LV_ALIGN_TOP_MID, 0, 70);
  lv_obj_set_style_text_color(confidenceLabel, lv_color_hex(0xFF9800), 0);
  
  // Create command label
  commandLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(commandLabel, "Command: None");
  lv_obj_align(commandLabel, LV_ALIGN_CENTER, 0, -20);
  lv_obj_set_style_text_font(commandLabel, &lv_font_montserrat_14, 0);
  
  // Create response label
  responseLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(responseLabel, "Response: None");
  lv_obj_align(responseLabel, LV_ALIGN_CENTER, 0, 20);
  lv_obj_set_style_text_font(responseLabel, &lv_font_montserrat_12, 0);
  
  // Create instruction label
  lv_obj_t *instructionLabel = lv_label_create(lv_screen_active());
  lv_label_set_text(instructionLabel, "Tap to simulate STT");
  lv_obj_align(instructionLabel, LV_ALIGN_BOTTOM_MID, 0, -20);
  lv_obj_set_style_text_color(instructionLabel, lv_color_hex(0x4CAF50), 0);
}

void updateStatus(const char* status) {
  lv_label_set_text(statusLabel, status);
  Serial.print("📱 Status: ");
  Serial.println(status);
}

void updateSTT(const char* stt) {
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "STT: %s", stt);
  lv_label_set_text(sttLabel, buffer);
  Serial.print("🎤 STT: ");
  Serial.println(stt);
}

void updateConfidence(int confidence) {
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "Confidence: %d%%", confidence);
  lv_label_set_text(confidenceLabel, buffer);
  Serial.print("📊 Confidence: ");
  Serial.print(confidence);
  Serial.println("%");
}

void updateCommand(const char* command) {
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "Command: %s", command);
  lv_label_set_text(commandLabel, buffer);
  Serial.print("🎯 Command: ");
  Serial.println(command);
}

void updateResponse(const char* response) {
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "Response: %s", response);
  lv_label_set_text(responseLabel, buffer);
  Serial.print("💬 Response: ");
  Serial.println(response);
}

void startSTTProcess() {
  static int currentCommandIndex = 0;
  
  // Cycle through commands
  VoiceCommand cmd = voiceCommands[currentCommandIndex];
  currentCommandIndex = (currentCommandIndex + 1) % commandCount;
  
  // Step 1: Listening
  currentState = LISTENING;
  updateStatus("Listening...");
  updateSTT("Capturing audio");
  updateConfidence(0);
  lv_task_handler();
  delay(1000);
  
  // Step 2: Processing Audio
  currentState = PROCESSING_AUDIO;
  updateStatus("Processing...");
  updateSTT("Analyzing audio");
  updateConfidence(25);
  lv_task_handler();
  delay(1000);
  
  // Step 3: Recognizing Speech
  currentState = RECOGNIZING_SPEECH;
  updateStatus("Recognizing...");
  updateSTT("Converting to text");
  updateConfidence(60);
  lv_task_handler();
  delay(1000);
  
  // Step 4: Command Recognition Complete
  currentState = EXECUTING_COMMAND;
  updateStatus("Recognized!");
  updateSTT("Command detected");
  updateConfidence(cmd.confidence);
  updateCommand(cmd.displayText);
  lv_task_handler();
  delay(500);
  
  // Step 5: Execute Command
  String response = processCommand(cmd.command);
  updateResponse(response.c_str());
  lv_task_handler();
  delay(1000);
  
  // Step 6: Play SFX if applicable
  if (response.indexOf("Playing") != -1 || response.indexOf("Starting") != -1 || 
      response.indexOf("Accelerating") != -1 || response.indexOf("Applying") != -1 || 
      response.indexOf("Backing") != -1) {
    currentState = PLAYING_SFX;
    updateStatus("Playing SFX...");
    updateSTT("Audio output");
    lv_task_handler();
    delay(500);
  }
  
  // Return to waiting state
  currentState = WAITING_FOR_SPEECH;
  updateStatus("Ready for next command");
  updateSTT("Waiting for speech...");
  updateConfidence(0);
  lv_task_handler();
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
