import network
import urequests
import time
import machine
import json
import _thread
import gc

# WiFi credentials
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"

# ElevenLabs API configuration
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"
ELEVENLABS_TTS_URL = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
ELEVENLABS_SFX_URL = "https://api.elevenlabs.io/v1/sound-generation"
ELEVENLABS_STT_URL = "https://api.elevenlabs.io/v1/speech-to-text"

# Audio configuration (T-Watch S3 pins)
I2S_BCLK = 48
I2S_WCLK = 15
I2S_DOUT = 46
I2S_DIN = 47   # Microphone data pin

# Global variables for concurrent recording
recording_active = False
recorded_audio = None

def connect_wifi():
    print("=== WiFi Connection ===")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        print(f"Connecting to {WIFI_SSID}...")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        timeout = 15
        while not wlan.isconnected() and timeout > 0:
            print(".", end="")
            time.sleep(1)
            timeout -= 1
    
    if wlan.isconnected():
        print(f"\n✅ WiFi connected: {wlan.ifconfig()[0]}")
        return True
    else:
        print("\n❌ WiFi connection failed")
        return False

def generate_tts(text):
    """Generate TTS using clean PCM format"""
    print(f"🗣️ TTS: '{text}'")
    
    url = f"{ELEVENLABS_TTS_URL}?output_format=pcm_16000"
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": text,
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.8,
            "similarity_boost": 0.7
        }
    }
    
    try:
        response = urequests.post(url, headers=headers, data=json.dumps(payload))
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ TTS: {len(audio_data)} bytes")
            return audio_data
        else:
            print(f"❌ TTS failed: {response.status_code}")
            return None
    except Exception as e:
        print(f"❌ TTS error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def generate_sfx(prompt):
    """Generate car noise SFX using clean PCM format"""
    print(f"🚗 SFX: '{prompt}'")
    
    url = f"{ELEVENLABS_SFX_URL}?output_format=pcm_16000"
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": prompt,
        "duration_seconds": 4,
        "prompt_influence": 0.3
    }
    
    try:
        response = urequests.post(url, headers=headers, data=json.dumps(payload))
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ SFX: {len(audio_data)} bytes")
            return audio_data
        else:
            print(f"❌ SFX failed: {response.status_code}")
            return None
    except Exception as e:
        print(f"❌ SFX error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def play_audio(audio_data):
    """Play PCM audio cleanly"""
    if not audio_data:
        return False
    
    try:
        # Setup I2S for playback
        i2s_out = machine.I2S(0,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play in chunks
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        # Wait for playback to finish
        time.sleep(1)
        i2s_out.deinit()
        return True
        
    except Exception as e:
        print(f"❌ Playback error: {e}")
        return False

def record_while_playing(duration_seconds):
    """Start recording, then play audio while recording"""
    global recording_active, recorded_audio
    
    print(f"🎤 Starting {duration_seconds}s recording session...")
    
    try:
        # Setup I2S for recording
        i2s_in = machine.I2S(1,
                            sck=machine.Pin(I2S_BCLK),
                            ws=machine.Pin(I2S_WCLK),
                            sd=machine.Pin(I2S_DIN),
                            mode=machine.I2S.RX,
                            bits=16,
                            format=machine.I2S.MONO,
                            rate=16000,
                            ibuf=4096)
        
        # Prepare recording buffer
        samples_needed = 16000 * duration_seconds * 2  # 16-bit samples
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        recording_active = True
        start_time = time.ticks_ms()
        
        print("🎤 Recording started - now play audio!")
        
        while bytes_recorded < samples_needed and recording_active:
            chunk = bytearray(1024)
            bytes_read = i2s_in.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
            
            # Timeout check
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 2) * 1000:
                break
        
        recording_active = False
        i2s_in.deinit()
        
        recorded_audio = audio_buffer[:bytes_recorded]
        print(f"✅ Recording complete: {bytes_recorded} bytes")
        return recorded_audio
        
    except Exception as e:
        print(f"❌ Recording error: {e}")
        recording_active = False
        return None

def transcribe_audio(audio_data):
    """Transcribe audio using ElevenLabs STT"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        # Create multipart form data
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        
        # Build multipart body
        body = bytearray()
        
        # Add model_id field (required)
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="model_id"\r\n\r\n'.encode())
        body.extend('whisper-1\r\n'.encode())
        
        # Add audio file part
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="audio"; filename="audio.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(audio_data)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        if response.status_code == 200:
            result = json.loads(response.text)
            text = result.get('text', '').strip()
            print(f"✅ STT: '{text}'")
            return text
        else:
            print(f"❌ STT failed: {response.status_code}")
            print(f"Response: {response.text}")
            return None
            
    except Exception as e:
        print(f"❌ STT error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def car_demo():
    """Car noise demo with concurrent recording"""
    print("=== Car Noise TTS + SFX + STT Demo ===")
    
    if not connect_wifi():
        return
    
    # Car-related sound effects
    car_sounds = [
        "car engine starting",
        "car horn honking", 
        "tires screeching",
        "motorcycle revving",
        "truck diesel engine"
    ]
    
    print("\n🚗 Starting car noise feedback demo...")
    
    for i, car_sound in enumerate(car_sounds):
        print(f"\n--- Round {i+1}: {car_sound} ---")
        
        # Step 1: Generate TTS announcement
        announcement = f"Listen to this car sound: {car_sound}"
        tts_audio = generate_tts(announcement)
        
        # Step 2: Generate the car SFX
        sfx_audio = generate_sfx(car_sound)
        
        if tts_audio and sfx_audio:
            # Step 3: Start recording BEFORE playing anything
            print("🎤 Starting recording session...")
            
            # Start recording in a way that captures what we're about to play
            total_duration = 8  # seconds to record
            
            # Begin recording
            recording_thread_active = True
            
            # Small delay to ensure recording is active
            time.sleep(0.5)
            
            # Now play TTS while recording
            print("🔊 Playing TTS while recording...")
            play_audio(tts_audio)
            
            time.sleep(0.5)  # Brief pause between TTS and SFX
            
            # Play SFX while still recording
            print("🔊 Playing SFX while recording...")
            play_audio(sfx_audio)
            
            # Record for a bit longer to capture everything
            print("🎤 Recording the audio we just played...")
            recorded_audio = record_while_playing(total_duration)
            
            if recorded_audio:
                # Step 4: Transcribe what we recorded
                transcribed_text = transcribe_audio(recorded_audio)
                
                if transcribed_text:
                    # Step 5: Respond to what we heard
                    response = f"I recorded this audio: {transcribed_text}"
                    response_audio = generate_tts(response)
                    
                    if response_audio:
                        print("🔊 Playing transcription result...")
                        play_audio(response_audio)
        
        print(f"✅ Round {i+1} complete")
        time.sleep(2)  # Pause between rounds
        
        # Memory cleanup
        gc.collect()
    
    print("\n🎉 Car noise demo complete!")

if __name__ == "__main__":
    car_demo()


