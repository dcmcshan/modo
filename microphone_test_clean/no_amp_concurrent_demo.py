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
I2S_DIN = 47

# Global recording variables
recording_buffer = None
recording_active = False
recording_complete = False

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
    """Generate TTS using clean PCM format (NO AMPLIFICATION)"""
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
    """Generate car noise SFX using clean PCM format (NO AMPLIFICATION)"""
    print(f"🚗 SFX: '{prompt}'")
    
    url = f"{ELEVENLABS_SFX_URL}?output_format=pcm_16000"
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": prompt,
        "duration_seconds": 3,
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

def play_clean_audio(audio_data):
    """Play PCM audio with NO amplification (like our working tests)"""
    if not audio_data:
        return False
    
    try:
        # Setup I2S for playback - CLEAN, NO AMPLIFICATION
        i2s_out = machine.I2S(0,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play in chunks with NO processing (like working tests)
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            
            # RAW PCM - NO AMPLIFICATION
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(1)
        i2s_out.deinit()
        return True
        
    except Exception as e:
        print(f"❌ Playback error: {e}")
        return False

def recording_thread(duration_seconds):
    """Recording function to run in thread"""
    global recording_buffer, recording_active, recording_complete
    
    try:
        print(f"🎤 Starting recording thread for {duration_seconds}s...")
        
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
        
        # Prepare buffer
        samples_needed = 16000 * duration_seconds * 2
        recording_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        recording_active = True
        start_time = time.ticks_ms()
        
        print("🎤 Recording thread active - ready for audio!")
        
        while bytes_recorded < samples_needed and recording_active:
            chunk = bytearray(1024)
            bytes_read = i2s_in.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                recording_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
            
            # Timeout check
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 3) * 1000:
                break
        
        recording_active = False
        recording_complete = True
        i2s_in.deinit()
        
        print(f"✅ Recording thread complete: {bytes_recorded} bytes")
        
    except Exception as e:
        print(f"❌ Recording thread error: {e}")
        recording_active = False
        recording_complete = True

def transcribe_audio_fixed(audio_data):
    """Transcribe audio using corrected parameters"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        body = bytearray()
        
        # Correct field name: "file" not "audio"
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="recording.wav"\r\n'.encode())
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

def concurrent_demo():
    """Demo with concurrent recording and clean audio playback"""
    global recording_buffer, recording_active, recording_complete
    
    print("=== Clean Concurrent Recording Demo ===")
    print("🔇 NO amplification - clean audio only")
    
    if not connect_wifi():
        return
    
    car_sounds = ["car engine starting", "car horn honking"]
    
    for i, car_sound in enumerate(car_sounds):
        print(f"\n--- Round {i+1}: {car_sound} ---")
        
        # Generate audio first
        announcement = f"Listen to: {car_sound}"
        tts_audio = generate_tts(announcement)
        sfx_audio = generate_sfx(car_sound)
        
        if tts_audio and sfx_audio:
            # Reset recording state
            recording_buffer = None
            recording_active = False
            recording_complete = False
            
            # Start recording thread FIRST
            print("🎤 Starting recording thread...")
            _thread.start_new_thread(recording_thread, (10,))
            
            # Wait for recording to be ready
            time.sleep(1)
            
            if recording_active:
                print("🔊 Playing TTS while recording...")
                play_clean_audio(tts_audio)
                
                time.sleep(0.5)
                
                print("🔊 Playing SFX while recording...")
                play_clean_audio(sfx_audio)
                
                # Wait for recording to complete
                timeout = 12
                while not recording_complete and timeout > 0:
                    time.sleep(0.5)
                    timeout -= 1
                
                if recording_buffer and len(recording_buffer) > 1000:
                    print("🔤 Attempting transcription...")
                    transcribed = transcribe_audio_fixed(recording_buffer)
                    
                    if transcribed:
                        response = f"I heard: {transcribed}"
                        response_audio = generate_tts(response)
                        if response_audio:
                            print("🔊 Playing response...")
                            play_clean_audio(response_audio)
        
        print(f"✅ Round {i+1} complete")
        time.sleep(2)
        gc.collect()
    
    print("\n🎉 Clean concurrent demo complete!")

if __name__ == "__main__":
    concurrent_demo()


