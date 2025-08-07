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
                  rate=16000,             # 16kHz like the working TTS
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

def generate_clean_sfx(prompt, duration_seconds=2):
    """Generate sound effects using URL parameter for PCM format like working TTS"""
    
    # Use URL parameter for output format (like the working TTS test)
    url_with_format = f"{ELEVENLABS_SOUND_EFFECTS_URL}?output_format=pcm_16000"
    
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": prompt,
        "duration_seconds": duration_seconds,
        "prompt_influence": 0.3
    }
    
    print(f"=== Clean SFX Generation ===")
    print(f"Prompt: '{prompt}'")
    print(f"Duration: {duration_seconds} seconds")
    print(f"URL: {url_with_format}")
    print(f"Format: PCM 16kHz (URL parameter method)")
    print(f"Payload: {json.dumps(payload)}")
    
    try:
        response = urequests.post(
            url_with_format,
            headers=headers,
            data=json.dumps(payload)
        )
        
        print(f"Response status: {response.status_code}")
        print(f"Content-Type: {response.headers.get('content-type', 'unknown')}")
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"Generated {len(audio_data)} bytes of SFX audio")
            
            # Check if it's PCM by looking at header
            if len(audio_data) >= 12:
                header = audio_data[:12]
                print(f"Audio header: {header[:4]} ... {header[8:12]}")
                if header[:4] == b'RIFF' and header[8:12] == b'WAVE':
                    print("✅ Got WAV/PCM format!")
                elif header[:3] == b'ID3' or header[:2] == b'\xff\xfb':
                    print("❌ Still MP3 format")
                else:
                    print("✅ Likely raw PCM data (no header)")
            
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

def play_clean_audio(audio_data):
    """Play audio data with no amplification (like working TTS)"""
    if audio_data:
        print(f"🔊 Playing {len(audio_data)} bytes of clean PCM audio...")
        
        # Play in chunks with no amplification (like working TTS)
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            
            # Ensure even number of bytes
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            
            # NO amplification - raw PCM like working TTS
            i2s.write(chunk)
            time.sleep_ms(1)
        
        print("✅ Clean SFX playback complete!")
    else:
        print("No audio data to play")

# Main execution
print("=== Clean SFX Test (Using Working TTS Method) ===")

# Connect to WiFi
connect_wifi()

# Test a simple sound effect
print(f"\n--- Testing: Simple bell chime ---")

# Generate SFX using URL parameter method (like working TTS)
sfx_audio = generate_clean_sfx("Simple bell chime", duration_seconds=2)

if sfx_audio:
    # Play with no amplification (like working TTS)
    play_clean_audio(sfx_audio)
else:
    print("SFX generation failed")

print("\nClean SFX test complete!")
i2s.deinit()


