/*
  Arduino eSpeak NG TTS Demo for T-Watch S3
  This example uses the arduino-espeak-ng library for professional speech synthesis
*/

#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <espeak.h>
#include <audio_tools.h>
#include <posix_fs.h>

// UI elements
lv_obj_t *status_label;
lv_obj_t *result_label;

// Test phrases
const char* test_phrases[] = {
    "hello",
    "world",
    "test",
    "audio"
};
int current_phrase_index = 0;

// Audio output
I2SStream i2s;
ESpeak espeak;

// Audio callback for eSpeak output
void audioCallback(int16_t* data, int len) {
    // Send audio data to I2S
    i2s.write(data, len * 2);
}

void setup()
{
    // Initialize the serial port
    Serial.begin(115200);
    Serial.println("=== T-Watch S3 eSpeak NG TTS Demo ===");

    // Initialize the watch
    Serial.println("Initializing watch...");
    instance.begin();
    Serial.println("Watch initialized successfully");

    // Initialize LVGL
    Serial.println("Initializing LVGL...");
    beginLvglHelper(instance);
    Serial.println("LVGL initialized successfully");

    // Set brightness to maximum
    Serial.println("Setting brightness to maximum...");
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);
    Serial.println("Brightness set to maximum");

    // Turn on the audio power
    Serial.println("Turning on audio power...");
    instance.powerControl(POWER_SPEAK, true);
    Serial.println("Audio power turned on");

    // Configure I2S for audio output
    Serial.println("Configuring I2S...");
    auto config = i2s.defaultConfig();
    config.sample_rate = 22050;
    config.bits_per_sample = 16;
    config.channels = 1;
    config.pin_bck = 48;  // BCLK
    config.pin_ws = 15;   // WCLK
    config.pin_data = 46; // DOUT
    i2s.begin(config);
    Serial.println("I2S configured successfully");

    // Initialize eSpeak NG
    Serial.println("Initializing eSpeak NG...");
    espeak.begin();
    espeak.setCallback(audioCallback);
    espeak.setVoice("en");
    espeak.setSpeed(150); // Words per minute
    espeak.setPitch(50);  // Pitch (0-100)
    espeak.setVolume(100); // Volume (0-100)
    Serial.println("eSpeak NG initialized successfully");

    // Create UI
    Serial.println("Creating eSpeak TTS demo screen...");
    
    // Status label
    status_label = lv_label_create(lv_screen_active());
    lv_label_set_text(status_label, "eSpeak NG TTS Demo Ready");
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 10);
    
    // Result label
    result_label = lv_label_create(lv_screen_active());
    lv_label_set_text(result_label, "Waiting for first test...");
    lv_obj_align(result_label, LV_ALIGN_CENTER, 0, 0);
    
    Serial.println("eSpeak TTS demo screen created successfully");
    Serial.println("Starting automatic eSpeak TTS tests...");
    
    // Start the first test after a short delay
    delay(2000);
}

static void speak_text_espeak(const char* text) {
    Serial.printf("TTS: said \"%s\"\n", text);
    
    if (status_label) {
        lv_label_set_text(status_label, "Speaking with eSpeak...");
    }
    
    // Use eSpeak NG to synthesize speech
    espeak.speak(text);
    
    // Wait for speech to complete
    while (espeak.isPlaying()) {
        delay(10);
    }
    
    if (status_label) {
        lv_label_set_text(status_label, "eSpeak TTS Complete");
    }
}

static void run_tts_test() {
    const char* phrase = test_phrases[current_phrase_index];
    
    Serial.printf("\n=== Test %d: \"%s\" ===\n", current_phrase_index + 1, phrase);
    
    // TTS Test with eSpeak NG
    speak_text_espeak(phrase);
    
    // Update UI
    if (result_label) {
        lv_label_set_text_fmt(result_label, "Last: \"%s\"", phrase);
    }
    
    // Move to next phrase
    current_phrase_index = (current_phrase_index + 1) % (sizeof(test_phrases) / sizeof(test_phrases[0]));
    
    Serial.printf("=== Test Complete ===\n\n");
}

void loop()
{
    lv_task_handler();
    
    // Run tests automatically every 8 seconds
    static unsigned long last_test_time = 0;
    unsigned long current_time = millis();
    
    if (current_time - last_test_time > 8000) {
        run_tts_test();
        last_test_time = current_time;
    }
    
    delay(5);
} 