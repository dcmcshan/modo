/*
 * Modo MVP Display Test - M5AtomS3R with Correct Display Settings
 * Tests the display with the working orientation settings
 * 
 * Hardware Requirements:
 * - M5AtomS3R 
 * - 128x32 I2C OLED display (SSD1306 or Ver.1.6)
 * 
 * Libraries Required:
 * - Adafruit GFX Library
 * - Adafruit SSD1306
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Display configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// I2C pins for M5AtomS3R
#define I2C_SDA 1   // Port A SDA for OLED
#define I2C_SCL 2   // Port A SCL for OLED

// Create custom TwoWire instance for Port A
TwoWire I2CPortA = TwoWire(0);

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &I2CPortA, OLED_RESET);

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
bool oled_available = false;
EyeState leftEye, rightEye;
Expression currentExpression = EXPR_NEUTRAL;
unsigned long lastExpressionChange = 0;
const unsigned long EXPRESSION_INTERVAL = 3000; // 3 seconds between expressions

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== Modo MVP Display Test ===");
  
  // Initialize I2C on Port A
  Serial.println("Initializing I2C on Port A...");
  I2CPortA.begin(I2C_SDA, I2C_SCL);
  Serial.println("I2C initialized on Port A (SDA: GPIO1, SCL: GPIO2)");
  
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
  
  // Initialize eye states
  initEyes();
  
  // Display initial status
  if (oled_available) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Modo MVP Ready");
    display.println("Display: OK");
    display.println("Eyes: Working");
    display.display();
    delay(2000);
  }
  
  Serial.println("Setup complete!");
  Serial.println("OLED available: " + String(oled_available));
  Serial.println("Display test with correct orientation!");
  
  lastExpressionChange = millis();
}

void loop() {
  // Cycle through expressions
  if (millis() - lastExpressionChange > EXPRESSION_INTERVAL) {
    currentExpression = (Expression)((currentExpression + 1) % EXPR_COUNT);
    lastExpressionChange = millis();
    
    Serial.println("Expression changed to: " + String(currentExpression));
  }
  
  // Update eye blinking
  updateBlinking();
  
  // Draw eyes
  if (oled_available) {
    drawEyes();
  }
  
  delay(50); // 20Hz update rate
}

void flipDisplay() {
  Serial.println("Flipping display orientation...");
  display.ssd1306_command(SSD1306_SEGREMAP | 0x01);  // Flip horizontally (fix mirroring)
  display.ssd1306_command(SSD1306_COMSCANINC);       // Flip vertically (fix vertical mirroring)
  display.ssd1306_command(SSD1306_SEGREMAP | 0x00);  // Flip horizontally again
  Serial.println("Display flipped horizontally twice and vertically!");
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
  
  display.println("Modo MVP");
  display.println("Expr:" + String(currentExpression));
  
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