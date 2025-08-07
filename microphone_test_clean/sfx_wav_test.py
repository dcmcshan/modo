import network
import urequests
import time
import machine
import json

# WiFi credentials
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"

# ElevenLabs API configuration
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_SOUND_EFFECTS_URL = "https://api.elevenlabs.io/v1/sound-generation"

# Configure I2S for audio output (T-Watch S3 speaker pins)
i2s = machine.I2S(0,
                  sck=machine.Pin(48),    # BCLK
                  ws=machine.Pin(15),     # WCLK  
                  sd=machine.Pin(46),     # DOUT
                  mode=machine.I2S.TX,
                  bits=16,
                  format=machine.I2S.MONO,
                  rate=22050,
                  ibuf=2048)

def connect_wifi():
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        print(f"Connecting to WiFi: {WIFI_SSID}")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        while not wlan.isconnected():
            print(".", end="")
            time.sleep(1)
    print(f"\nWiFi connected: {wlan.ifconfig()[0]}")

def generate_sfx_wav(prompt, duration_seconds=2):
    """Generate sound effects using ElevenLabs API with WAV format"""
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": prompt,
        "duration_seconds": duration_seconds,
        "prompt_influence": 0.3,
        "output_format": "wav"  # Try to force WAV format
    }
    
    print(f"=== SFX Generation (WAV) ===")
    print(f"Prompt: '{prompt}'")
    print(f"Duration: {duration_seconds} seconds")
    print(f"Format: WAV requested")
    print(f"Payload: {json.dumps(payload)}")
    
    try:
        response = urequests.post(
            ELEVENLABS_SOUND_EFFECTS_URL,
            headers=headers,
            data=json.dumps(payload)
        )
        
        print(f"Response status: {response.status_code}")
        print(f"Content-Type: {response.headers.get('content-type', 'unknown')}")
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"Generated {len(audio_data)} bytes of SFX audio")
            
            # Check if it's actually WAV by looking at header
            if len(audio_data) >= 12:
                header = audio_data[:12]
                print(f"Audio header: {header[:4]} ... {header[8:12]}")
                if header[:4] == b'RIFF' and header[8:12] == b'WAVE':
                    print("✅ Confirmed WAV format!")
                elif header[:3] == b'ID3' or header[:2] == b'\xff\xfb':
                    print("❌ Still MP3 format despite WAV request")
                else:
                    print("❓ Unknown audio format")
            
            return audio_data
        else:
            print(f"SFX generation failed: {response.status_code}")
            print(f"Response: {response.text}")
            return None
            
    except Exception as e:
        print(f"SFX generation error: {e}")
        return None
    finally:
        response.close()

def play_audio(audio_data):
    """Play audio data through I2S"""
    if audio_data:
        print(f"Playing {len(audio_data)} bytes of audio...")
        i2s.write(audio_data)
        print("Audio playback complete!")
    else:
        print("No audio data to play")

# Main execution
print("=== ElevenLabs SFX WAV Test ===")

# Connect to WiFi
connect_wifi()

print(f"\n--- Testing: Simple bell sound ---")

# Generate SFX with WAV format request
sfx_audio = generate_sfx_wav("Simple bell sound", duration_seconds=1)

if sfx_audio:
    # Play the SFX
    play_audio(sfx_audio)
else:
    print("SFX generation failed")

print("\nSFX WAV test complete!")
i2s.deinit()


