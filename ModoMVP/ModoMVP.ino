/*
 * Modo MVP - M5AtomS3R Complete Demo
 * Combines ignition sound, IMU reading, and emotional eyes display
 * Features acceleration-based engine sound with volume control
 * Eyes track motion direction (pitch/roll/yaw)
 * 
 * Hardware Requirements:
 * - M5AtomS3R with EchoBase module
 * - 128x32 I2C OLED display (SSD1306)
 * - BMI270 9DOF IMU (built-in)
 * 
 * Libraries Required:
 * - M5AtomS3
 * - Adafruit GFX Library
 * - Adafruit SSD1306
 * - SparkFun BMI270 Arduino Library
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "SparkFun_BMI270_Arduino_Library.h"
#include "M5EchoBase.h"
#include "ignition_clean_v3.h"
#include "elevenlabs_vroom_single.h"
#include "driver/i2s.h"

// Audio configuration
#define SAMPLE_RATE 22050
#define BUFFER_SIZE (1024 * 96)  // 96KB buffer

// Audio buffer (not needed with EchoBase, but keeping for compatibility)
static uint8_t *audio_buffer = nullptr;

// Display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// I2C pins for M5AtomS3R
#define I2C_SDA_OLED 1   // Port A SDA for OLED
#define I2C_SCL_OLED 2   // Port A SCL for OLED
#define I2C_SDA_IMU 45   // Built-in I2C for IMU
#define I2C_SCL_IMU 0    // Built-in I2C for IMU
#define ECHOBASE_SDA_PIN 38  // EchoBase SDA
#define ECHOBASE_SCL_PIN 39  // EchoBase SCL

// Eye configuration
#define EYE_SIZE 12
#define EYE_GAP 20
#define LEFT_EYE_X (SCREEN_WIDTH/2 - EYE_GAP/2 - EYE_SIZE)
#define RIGHT_EYE_X (SCREEN_WIDTH/2 + EYE_GAP/2)
#define EYE_Y (SCREEN_HEIGHT/2)

// Expression definitions
enum Expression {
  EXPR_NEUTRAL = 0,
  EXPR_HAPPY,
  EXPR_SAD,
  EXPR_SURPRISED,
  EXPR_ANGRY,
  EXPR_SLEEPY,
  EXPR_COUNT
};

// Eye state structure
struct EyeState {
  float pupil_x, pupil_y;
  float target_x, target_y;
  float eyelid_openness;
  bool blinking;
  unsigned long last_blink;
  unsigned long blink_interval;
};

// Global variables
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
BMI270 bmi270;
M5EchoBase echobase(I2S_NUM_0);
TwoWire WireOLED = TwoWire(0);  // I2C0 for OLED
TwoWire WireIMU = TwoWire(1);   // I2C1 for IMU

bool audio_available = false;
bool imu_available = false;
bool oled_available = false;

EyeState leftEye, rightEye;
Expression currentExpression = EXPR_NEUTRAL;
unsigned long lastExpressionChange = 0;
const unsigned long EXPRESSION_INTERVAL = 3000; // 3 seconds between expressions

// Engine sound variables
bool engine_running = false;
bool ignition_played = false;
unsigned long last_engine_time = 0;
const unsigned long ENGINE_INTERVAL = 100; // 100ms between engine sounds
float current_volume = 75.0;
float acceleration_threshold = 0.5; // Minimum acceleration to trigger engine sound
float max_acceleration = 3.0; // Maximum acceleration for volume scaling

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== Modo MVP - M5AtomS3R Complete Demo ===");
  
  // Initialize I2C buses
  Serial.println("Initializing I2C buses...");
  WireOLED.begin(I2C_SDA_OLED, I2C_SCL_OLED);
  WireIMU.begin(I2C_SDA_IMU, I2C_SCL_IMU);
  delay(100);
  
  // Initialize Audio System using EchoBase
  Serial.println("Initializing EchoBase Audio System...");
  
  // Initialize EchoBase
  if (echobase.init(SAMPLE_RATE, ECHOBASE_SDA_PIN, ECHOBASE_SCL_PIN, 7, 6, 5, 8, Wire)) {
    Serial.println("EchoBase initialized successfully!");
    echobase.setSpeakerVolume(30);  // Start with low volume
    echobase.setMute(false);
    audio_available = true;
    Serial.println("Audio system ready!");
    
    // Play initial ignition sound
    Serial.println("Playing ignition sound...");
    bool success = playAudio((const uint8_t*)ignition_clean_v3, sizeof(ignition_clean_v3));
    Serial.println("Ignition play result: " + String(success ? "SUCCESS" : "FAILED"));
    ignition_played = true;
  } else {
    Serial.println("EchoBase initialization failed!");
    audio_available = false;
  }
  
  // Initialize OLED Display
  Serial.println("Initializing OLED display...");
  if (display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("OLED initialized at 0x3C!");
    flipDisplay();
    oled_available = true;
  } else if (display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
    Serial.println("OLED found at 0x3D!");
    flipDisplay();
    oled_available = true;
  } else {
    Serial.println("OLED not found!");
  }
  
  // Initialize IMU
  Serial.println("Initializing IMU...");
  if (bmi270.beginI2C(BMI2_I2C_PRIM_ADDR, WireIMU)) {
    Serial.println("BMI270 IMU initialized successfully!");
    imu_available = true;
  } else {
    Serial.println("BMI270 IMU initialization failed!");
  }
  
  // Initialize eye states
  initEyes();
  
  // Display initial status
  if (oled_available) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Modo MVP Ready");
    display.println("Audio: " + String(audio_available ? "OK" : "FAIL"));
    display.println("IMU: " + String(imu_available ? "OK" : "FAIL"));
    display.println("OLED: " + String(oled_available ? "OK" : "FAIL"));
    display.display();
    delay(2000);
  }
  
  Serial.println("Setup complete!");
  Serial.println("Audio available: " + String(audio_available));
  Serial.println("IMU available: " + String(imu_available));
  Serial.println("OLED available: " + String(oled_available));
  Serial.println("Tilt device to trigger engine sound!");
  
  lastExpressionChange = millis();
}

void flipDisplay() {
  Serial.println("Flipping display orientation...");
  display.ssd1306_command(SSD1306_SEGREMAP | 0x01);  // Flip horizontally (fix mirroring)
  display.ssd1306_command(SSD1306_COMSCANINC);       // Flip vertically (fix vertical mirroring)
  display.ssd1306_command(SSD1306_SEGREMAP | 0x00);  // Flip horizontally again
  Serial.println("Display flipped horizontally twice and vertically!");
}

void loop() {
  
  // Read IMU data
  if (imu_available) {
    bmi270.getSensorData();
    
    // Update eye gaze based on IMU
    updateEyeGaze();
    
    // Handle acceleration-based engine sound
    handleAccelerationAudio();
  }
  
  // Cycle through expressions
  if (millis() - lastExpressionChange > EXPRESSION_INTERVAL) {
    currentExpression = (Expression)((currentExpression + 1) % EXPR_COUNT);
    lastExpressionChange = millis();
    
    Serial.println("Expression changed to: " + String(currentExpression));
  }
  
  // Debug motion data every 2 seconds
  static unsigned long last_debug = 0;
  if (imu_available && millis() - last_debug > 2000) {
    Serial.println("Motion - Roll:" + String(bmi270.data.gyroX, 2) + 
                   " Pitch:" + String(bmi270.data.gyroY, 2) + 
                   " Yaw:" + String(bmi270.data.gyroZ, 2) +
                   " Gaze X:" + String(leftEye.pupil_x, 2) + 
                   " Gaze Y:" + String(leftEye.pupil_y, 2));
    last_debug = millis();
  }
  
  // Update eye blinking
  updateBlinking();
  
  // Draw eyes
  if (oled_available) {
    drawEyes();
  }
  
  delay(50); // 20Hz update rate
}

void initEyes() {
  leftEye.pupil_x = 0;
  leftEye.pupil_y = 0;
  leftEye.target_x = 0;
  leftEye.target_y = 0;
  leftEye.eyelid_openness = 1.0;
  leftEye.blinking = false;
  leftEye.last_blink = millis();
  leftEye.blink_interval = 3000 + random(2000); // 3-5 seconds
  
  rightEye.pupil_x = 0;
  rightEye.pupil_y = 0;
  rightEye.target_x = 0;
  rightEye.target_y = 0;
  rightEye.eyelid_openness = 1.0;
  rightEye.blinking = false;
  rightEye.last_blink = millis();
  rightEye.blink_interval = 3000 + random(2000); // 3-5 seconds
}

void updateEyeGaze() {
  // Calculate motion direction from gyroscope data (pitch/roll/yaw)
  // Gyro data gives us angular velocity - we'll use this to determine gaze direction
  
  // Convert gyro data to gaze direction
  // Roll (rotation around X-axis) -> horizontal eye movement
  // Pitch (rotation around Y-axis) -> vertical eye movement
  // Yaw (rotation around Z-axis) -> slight horizontal adjustment
  
  float roll_gaze = constrain(bmi270.data.gyroX * 0.05, -1.0, 1.0);   // Roll -> horizontal
  float pitch_gaze = constrain(bmi270.data.gyroY * 0.05, -1.0, 1.0); // Pitch -> vertical
  float yaw_adjustment = constrain(bmi270.data.gyroZ * 0.02, -0.5, 0.5); // Yaw -> slight horizontal
  
  // Combine roll and yaw for horizontal gaze
  float gaze_x = constrain(roll_gaze + yaw_adjustment, -1.0, 1.0);
  float gaze_y = pitch_gaze;
  
  // Set target gaze positions
  leftEye.target_x = gaze_x;
  leftEye.target_y = gaze_y;
  rightEye.target_x = gaze_x;
  rightEye.target_y = gaze_y;
  
  // Smooth movement towards target (increased responsiveness)
  leftEye.pupil_x += (leftEye.target_x - leftEye.pupil_x) * 0.15;
  leftEye.pupil_y += (leftEye.target_y - leftEye.pupil_y) * 0.15;
  rightEye.pupil_x += (rightEye.target_x - rightEye.pupil_x) * 0.15;
  rightEye.pupil_y += (rightEye.target_y - rightEye.pupil_y) * 0.15;
}

void updateBlinking() {
  unsigned long now = millis();
  
  // Check if it's time to blink
  if (now - leftEye.last_blink > leftEye.blink_interval) {
    leftEye.blinking = true;
    leftEye.last_blink = now;
    leftEye.blink_interval = 3000 + random(2000);
  }
  
  if (now - rightEye.last_blink > rightEye.blink_interval) {
    rightEye.blinking = true;
    rightEye.last_blink = now;
    rightEye.blink_interval = 3000 + random(2000);
  }
  
  // Update eyelid openness during blinking
  if (leftEye.blinking) {
    leftEye.eyelid_openness -= 0.1;
    if (leftEye.eyelid_openness <= 0.1) {
      leftEye.eyelid_openness = 0.1;
      leftEye.blinking = false;
    }
  } else {
    leftEye.eyelid_openness += 0.05;
    if (leftEye.eyelid_openness > 1.0) leftEye.eyelid_openness = 1.0;
  }
  
  if (rightEye.blinking) {
    rightEye.eyelid_openness -= 0.1;
    if (rightEye.eyelid_openness <= 0.1) {
      rightEye.eyelid_openness = 0.1;
      rightEye.blinking = false;
    }
  } else {
    rightEye.eyelid_openness += 0.05;
    if (rightEye.eyelid_openness > 1.0) rightEye.eyelid_openness = 1.0;
  }
}

void drawEyes() {
  display.clearDisplay();
  
  // Draw left eye
  drawEye(LEFT_EYE_X, EYE_Y, leftEye, currentExpression);
  
  // Draw right eye
  drawEye(RIGHT_EYE_X, EYE_Y, rightEye, currentExpression);
  
  // Draw status information
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  
  if (engine_running) {
    display.println("ENGINE ON");
    display.println("Vol:" + String((int)current_volume) + "%");
  } else {
    display.println("Engine OFF");
    display.println("Expr:" + String(currentExpression));
  }
  
  // Show motion direction indicators
  if (imu_available) {
    display.setCursor(0, 24);
    if (abs(bmi270.data.gyroX) > 0.1) {
      display.print("R:" + String(bmi270.data.gyroX, 1));
    }
    if (abs(bmi270.data.gyroY) > 0.1) {
      display.print(" P:" + String(bmi270.data.gyroY, 1));
    }
  }
  
  display.display();
}

void drawEye(int centerX, int centerY, EyeState& eye, Expression expr) {
  int eyeRadius = EYE_SIZE / 2;
  
  // Apply expression modifications
  float eyeScale = 1.0;
  float pupilScale = 1.0;
  float eyeOffsetY = 0;
  
  switch (expr) {
    case EXPR_HAPPY:
      eyeScale = 1.2;
      eyeOffsetY = -2;
      break;
    case EXPR_SAD:
      eyeScale = 0.8;
      eyeOffsetY = 2;
      break;
    case EXPR_SURPRISED:
      eyeScale = 1.3;
      pupilScale = 0.7;
      break;
    case EXPR_ANGRY:
      eyeScale = 0.9;
      eyeOffsetY = -1;
      break;
    case EXPR_SLEEPY:
      eyeScale = 0.7;
      eyeOffsetY = 1;
      break;
    default:
      break;
  }
  
  // Draw eye outline
  int adjustedRadius = eyeRadius * eyeScale;
  int adjustedY = centerY + eyeOffsetY;
  
  // Apply eyelid occlusion
  int topOcclusion = (1.0 - eye.eyelid_openness) * adjustedRadius;
  int bottomOcclusion = (1.0 - eye.eyelid_openness) * adjustedRadius * 0.5;
  
  // Draw eye (circle with occlusion)
  display.drawCircle(centerX, adjustedY, adjustedRadius, WHITE);
  
  // Draw pupil
  int pupilX = centerX + (eye.pupil_x * adjustedRadius * 0.5);
  int pupilY = adjustedY + (eye.pupil_y * adjustedRadius * 0.5);
  int pupilRadius = (adjustedRadius * 0.3) * pupilScale;
  
  display.fillCircle(pupilX, pupilY, pupilRadius, WHITE);
  
  // Draw eyelid occlusion
  if (topOcclusion > 0) {
    display.fillRect(centerX - adjustedRadius, adjustedY - adjustedRadius, 
                     adjustedRadius * 2, topOcclusion, BLACK);
  }
  if (bottomOcclusion > 0) {
    display.fillRect(centerX - adjustedRadius, adjustedY + adjustedRadius - bottomOcclusion, 
                     adjustedRadius * 2, bottomOcclusion, BLACK);
  }
}

void handleAccelerationAudio() {
  // Calculate total acceleration magnitude
  float accel_magnitude = sqrt(
    bmi270.data.accelX * bmi270.data.accelX + 
    bmi270.data.accelY * bmi270.data.accelY + 
    bmi270.data.accelZ * bmi270.data.accelZ
  );
  
  // Check if acceleration exceeds threshold
  if (accel_magnitude > acceleration_threshold) {
    if (!engine_running) {
      engine_running = true;
      Serial.println("Engine started! Acceleration: " + String(accel_magnitude, 2));
    }
    
    // Calculate volume based on acceleration (75% to 100%)
    float acceleration_ratio = (accel_magnitude / max_acceleration);
    if (acceleration_ratio > 1.0f) acceleration_ratio = 1.0f;
    current_volume = 75.0 + (25.0 * acceleration_ratio);
    
    // Volume is controlled by the audio system (no direct volume control with legacy I2S)
    
    // Play engine sound at intervals
    unsigned long now = millis();
    if (now - last_engine_time > ENGINE_INTERVAL) {
      playEngineSound();
      last_engine_time = now;
    }
  } else {
    if (engine_running) {
      engine_running = false;
      Serial.println("Engine stopped. Acceleration: " + String(accel_magnitude, 2));
      
      // Reset volume to default
      current_volume = 75.0;
    }
  }
}

void playEngineSound() {
  if (!audio_available) {
    return;
  }
  
  // Play the ElevenLabs VROOM sound
  bool success = playAudio((const uint8_t*)elevenlabs_vroom_single, sizeof(elevenlabs_vroom_single));
  if (!success) {
    Serial.println("Failed to play engine vroom sound");
  }
}

// Audio system functions using legacy I2S API (compatible with M5EchoBase)

bool playAudio(const uint8_t* audio_data, size_t data_size) {
  if (!audio_available) {
    Serial.println("Audio system not available");
    return false;
  }
  
  // Set volume based on current_volume (convert from 0-100 to 0-100 for EchoBase)
  int volume = (int)current_volume;
  echobase.setSpeakerVolume(volume);
  echobase.setMute(false);
  
  // Use EchoBase play method instead of direct I2S
  bool result = echobase.play(audio_data, data_size);
  
  if (!result) {
    Serial.println("Failed to play audio via EchoBase");
    return false;
  }
  
  return true;
}