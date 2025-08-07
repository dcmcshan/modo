import network
import urequests
import time
import machine
import json

# WiFi credentials
WIFI_SSID = "DanielPhone"
WIFI_PASSWORD = "danielphone"

# ElevenLabs API configuration
ELEVENLABS_API_KEY = "sk-proj-Fzs1YOcLBgDXPJr5Rqr8YBZb0sS_yFoSMF5kDEIXqhGQpKyb4PdJnYfTT3BlbkFJrjPl8mTbYhbqVwXz9QxjTCcA"
ELEVENLABS_SOUND_EFFECTS_URL = "https://api.elevenlabs.io/v1/sound-generation"

# Configure I2S for audio output (T-Watch S3 speaker pins)
i2s = machine.I2S(0,
                  sck=machine.Pin(48),    # BCLK
                  ws=machine.Pin(15),     # WCLK  
                  sd=machine.Pin(46),     # DOUT
                  mode=machine.I2S.TX,
                  bits=16,
                  format=machine.I2S.MONO,
                  rate=22050,             # Sample rate that worked well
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

def generate_sfx(prompt, duration_seconds=3):
    """Generate sound effects using ElevenLabs API"""
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": prompt,
        "duration_seconds": duration_seconds,
        "prompt_influence": 0.3
    }
    
    print(f"=== SFX Generation ===")
    print(f"Prompt: '{prompt}'")
    print(f"Duration: {duration_seconds} seconds")
    print(f"URL: {ELEVENLABS_SOUND_EFFECTS_URL}")
    print(f"Payload: {json.dumps(payload)}")
    
    try:
        response = urequests.post(
            ELEVENLABS_SOUND_EFFECTS_URL,
            headers=headers,
            data=json.dumps(payload)  # Send as JSON string
        )
        
        print(f"Response status: {response.status_code}")
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"Generated {len(audio_data)} bytes of SFX audio")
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
print("=== ElevenLabs SFX Test ===")

# Connect to WiFi
connect_wifi()

# Test different sound effects
sfx_prompts = [
    "A gentle bell chime",
    "Ocean waves crashing",
    "Bird chirping in the morning"
]

for prompt in sfx_prompts:
    print(f"\n--- Testing: {prompt} ---")
    
    # Generate SFX
    sfx_audio = generate_sfx(prompt, duration_seconds=2)
    
    if sfx_audio:
        # Play the SFX
        play_audio(sfx_audio)
        
        # Wait between tests
        time.sleep(1)
    else:
        print("Skipping playback due to generation failure")

print("\nSFX test complete!")
i2s.deinit()


