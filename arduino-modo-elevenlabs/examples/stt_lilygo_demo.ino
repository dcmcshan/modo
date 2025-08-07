/*
 * STT LilyGo Demo
 * Speech-to-Text simulation using LilyGo libraries
 * 
 * This demo demonstrates:
 * 1. STT: Simulated speech recognition with clear process steps
 * 2. SFX: Car sound effects playback using LilyGo audio
 * 3. Display: Shows STT process on T-Watch S3 screen
 */

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include "../config.h"
#include "../car_sounds/car_sounds_index.h"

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

// UI elements
lv_obj_t *statusLabel;
lv_obj_t *sttLabel;
lv_obj_t *confidenceLabel;
lv_obj_t *commandLabel;
lv_obj_t *responseLabel;

void setup() {
  Serial.begin(115200);
  Serial.println("=== STT LilyGo Demo ===");
  
  // Initialize LilyGo device
  instance.begin();
  beginLvglHelper(instance);
  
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
  
  // Handle touch input using LilyGo touch API
  if (instance.touch.isTouched()) {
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
  
  Serial.println("🔴 ===== STT PROCESS START =====");
  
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
  
  Serial.println("🟢 ===== STT PROCESS COMPLETE =====");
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
      Serial.print("   - Playing ");
      Serial.print(car_sounds[i].length);
      Serial.println(" samples");
      
      // Play the sound using LilyGo audio system
      instance.player.playWAV((uint8_t*)car_sounds[i].data, car_sounds[i].length * 2);
      
      Serial.println("   - ✅ Sound playback complete!");
      break;
    }
  }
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
