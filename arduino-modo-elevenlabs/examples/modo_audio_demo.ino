/*
 * Modo Audio Demo
 * Demonstrates both car sounds and TTS audio playback
 */

#include <driver/i2s.h>
#include "../config.h"

// Include audio libraries
#include "../car_sounds/car_sounds_index.h"
#include "../tts_audio/tts_index.h"

// Audio player class for both car sounds and TTS
class ModoAudioPlayer {
private:
    int current_car_sound;
    int current_tts;
    
public:
    ModoAudioPlayer() : current_car_sound(0), current_tts(0) {}
    
    // Play car sound by name
    void playCarSound(const char* sound_name) {
        for (int i = 0; i < car_sounds_count; i++) {
            if (strcmp(car_sounds[i].name, sound_name) == 0) {
                playCarSoundByIndex(i);
                return;
            }
        }
        Serial.printf("Car sound '%s' not found\n", sound_name);
    }
    
    // Play car sound by index
    void playCarSoundByIndex(int index) {
        if (index < 0 || index >= car_sounds_count) {
            Serial.println("Invalid car sound index");
            return;
        }
        
        const car_sound_t* sound = &car_sounds[index];
        Serial.printf("Playing car sound: %s (length: %d samples)\n", sound->name, sound->length);
        
        // Play the sound through I2S
        size_t bytesWritten = 0;
        
        for (size_t i = 0; i < sound->length; i += 512) { // Process in chunks
            size_t chunk_size = min(512, sound->length - i);
            i2s_write(I2S_NUM_0, &sound->data[i], chunk_size * 2, &bytesWritten, portMAX_DELAY);
        }
        
        Serial.println("Car sound playback complete");
    }
    
    // Play TTS audio by name
    void playTTS(const char* phrase_name) {
        for (int i = 0; i < tts_count; i++) {
            if (strcmp(tts_library[i].name, phrase_name) == 0) {
                playTTSByIndex(i);
                return;
            }
        }
        Serial.printf("TTS phrase '%s' not found\n", phrase_name);
    }
    
    // Play TTS audio by index
    void playTTSByIndex(int index) {
        if (index < 0 || index >= tts_count) {
            Serial.println("Invalid TTS index");
            return;
        }
        
        const tts_audio_t* tts = &tts_library[index];
        Serial.printf("Playing TTS: %s - '%s' (length: %d samples)\n", tts->name, tts->text, tts->length);
        
        // Play the TTS through I2S
        size_t bytesWritten = 0;
        
        for (size_t i = 0; i < tts->length; i += 512) { // Process in chunks
            size_t chunk_size = min(512, tts->length - i);
            i2s_write(I2S_NUM_0, &tts->data[i], chunk_size * 2, &bytesWritten, portMAX_DELAY);
        }
        
        Serial.println("TTS playback complete");
    }
    
    // Play next car sound in sequence
    void playNextCarSound() {
        playCarSoundByIndex(current_car_sound);
        current_car_sound = (current_car_sound + 1) % car_sounds_count;
    }
    
    // Play next TTS in sequence
    void playNextTTS() {
        playTTSByIndex(current_tts);
        current_tts = (current_tts + 1) % tts_count;
    }
    
    // List all available car sounds
    void listCarSounds() {
        Serial.println("Available car sounds:");
        for (int i = 0; i < car_sounds_count; i++) {
            Serial.printf("  %d: %s\n", i, car_sounds[i].name);
        }
    }
    
    // List all available TTS phrases
    void listTTS() {
        Serial.println("Available TTS phrases:");
        for (int i = 0; i < tts_count; i++) {
            Serial.printf("  %d: %s - '%s'\n", i, tts_library[i].name, tts_library[i].text);
        }
    }
    
    // Demo sequence: Car sound followed by TTS
    void playModoSequence(const char* car_sound, const char* tts_phrase) {
        Serial.println("=== Modo Audio Sequence ===");
        playCarSound(car_sound);
        delay(500); // Brief pause between sounds
        playTTS(tts_phrase);
        Serial.println("=== Sequence Complete ===\n");
    }
};

ModoAudioPlayer audioPlayer;

void setup() {
    Serial.begin(115200);
    Serial.println("Modo Audio Demo");
    Serial.println("Combining car sounds and TTS audio");
    
    // Initialize I2S
    initI2S();
    
    // List available audio
    audioPlayer.listCarSounds();
    Serial.println();
    audioPlayer.listTTS();
    Serial.println();
    
    Serial.println("Demo ready! Playing sequences...");
}

void loop() {
    static unsigned long lastSequence = 0;
    static int sequenceIndex = 0;
    
    if (millis() - lastSequence > 8000) { // Every 8 seconds
        switch (sequenceIndex) {
            case 0:
                audioPlayer.playModoSequence("ignition", "hello_modo");
                break;
            case 1:
                audioPlayer.playModoSequence("acceleration", "lets_go");
                break;
            case 2:
                audioPlayer.playModoSequence("braking", "slow_down");
                break;
            case 3:
                audioPlayer.playModoSequence("backup", "backing_up");
                break;
            case 4:
                audioPlayer.playModoSequence("engine_start", "hello_modo");
                break;
            default:
                sequenceIndex = 0;
                break;
        }
        
        sequenceIndex++;
        lastSequence = millis();
    }
    
    delay(100);
}

void initI2S() {
    Serial.println("Initializing I2S...");
    
    const i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = 44100,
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

// Interactive commands via Serial
void handleSerialCommands() {
    if (Serial.available()) {
        String command = Serial.readStringUntil('\n');
        command.trim();
        
        if (command == "car list") {
            audioPlayer.listCarSounds();
        } else if (command == "tts list") {
            audioPlayer.listTTS();
        } else if (command.startsWith("car ")) {
            String sound_name = command.substring(4);
            audioPlayer.playCarSound(sound_name.c_str());
        } else if (command.startsWith("tts ")) {
            String phrase_name = command.substring(4);
            audioPlayer.playTTS(phrase_name.c_str());
        } else if (command == "car next") {
            audioPlayer.playNextCarSound();
        } else if (command == "tts next") {
            audioPlayer.playNextTTS();
        } else if (command == "demo") {
            audioPlayer.playModoSequence("ignition", "hello_modo");
        } else {
            Serial.println("Commands:");
            Serial.println("  car list - List car sounds");
            Serial.println("  tts list - List TTS phrases");
            Serial.println("  car <name> - Play car sound");
            Serial.println("  tts <name> - Play TTS phrase");
            Serial.println("  car next - Play next car sound");
            Serial.println("  tts next - Play next TTS phrase");
            Serial.println("  demo - Play demo sequence");
        }
    }
}
