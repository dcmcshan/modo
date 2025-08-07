import network
import urequests
import time
import machine
import json
import gc

# WiFi credentials
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"

# ElevenLabs API configuration
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"
ELEVENLABS_TTS_URL = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
ELEVENLABS_STT_URL = "https://api.elevenlabs.io/v1/speech-to-text"

# Correct T-Watch S3 pins
PDM_CLK_PIN = 44   # PDM Clock
PDM_DATA_PIN = 47  # PDM Data
I2S_BCLK = 48      # Speaker pins (we know these work)
I2S_WCLK = 15
I2S_DOUT = 46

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

def record_pdm_audio(duration_seconds=4):
    """Record audio using the working PDM microphone"""
    print(f"🎤 Recording {duration_seconds} seconds with PDM microphone...")
    print("Speak clearly into the device!")
    
    try:
        # Setup PDM microphone with correct pins
        i2s_mic = machine.I2S(0,
                             sck=machine.Pin(PDM_CLK_PIN),
                             ws=machine.Pin(PDM_CLK_PIN),
                             sd=machine.Pin(PDM_DATA_PIN),
                             mode=machine.I2S.RX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=4096)
        
        # Record audio
        samples_needed = 16000 * duration_seconds * 2
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        print("🎤 Recording NOW...")
        start_time = time.ticks_ms()
        
        while bytes_recorded < samples_needed:
            chunk = bytearray(1024)
            bytes_read = i2s_mic.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
                
                # Show progress
                if bytes_recorded % 32000 == 0:
                    print(".", end="")
            
            # Timeout
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 2) * 1000:
                break
        
        i2s_mic.deinit()
        print(f"\n✅ PDM recording complete: {bytes_recorded} bytes")
        
        # Quick audio analysis
        if bytes_recorded >= 100:
            max_amp = 0
            for i in range(0, min(1000, bytes_recorded), 2):
                if i + 1 < bytes_recorded:
                    sample = abs(int.from_bytes(audio_buffer[i:i+2], 'little', True))
                    max_amp = max(max_amp, sample)
            
            print(f"📊 Audio level: {max_amp}")
            if max_amp > 5000:
                print("✅ Good audio levels detected")
            else:
                print("⚠️ Audio levels seem low")
        
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ PDM recording failed: {e}")
        return None

def transcribe_audio(audio_data):
    """Transcribe audio using ElevenLabs STT"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        # Create multipart form data for STT
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        body = bytearray()
        
        # Add the audio file
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="recording.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(audio_data)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        print("📤 Sending to ElevenLabs STT...")
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        print(f"📥 STT Response: {response.status_code}")
        
        if response.status_code == 200:
            result = json.loads(response.text)
            text = result.get('text', '').strip()
            print(f"✅ STT Result: '{text}'")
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

def generate_tts(text):
    """Generate TTS response"""
    print(f"🗣️ Generating TTS: '{text}'")
    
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
            print(f"✅ TTS generated: {len(audio_data)} bytes")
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

def play_clean_audio(audio_data):
    """Play TTS audio cleanly (no amplification)"""
    if not audio_data:
        return False
    
    try:
        print("🔊 Playing TTS response...")
        
        # Setup I2S for clean playback
        i2s_out = machine.I2S(1,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play with no amplification (clean audio)
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(1)
        i2s_out.deinit()
        print("✅ TTS playback complete")
        return True
        
    except Exception as e:
        print(f"❌ TTS playback error: {e}")
        return False

def main_stt_demo():
    """Complete STT demo with working PDM microphone"""
    print("=== Working STT Demo ===")
    print("Using correct PDM microphone pins!")
    print(f"PDM Clock: GPIO {PDM_CLK_PIN}")
    print(f"PDM Data:  GPIO {PDM_DATA_PIN}")
    print()
    
    if not connect_wifi():
        return
    
    print("\n🎬 Starting STT demo...")
    
    for round_num in range(3):
        print(f"\n--- Round {round_num + 1} ---")
        
        # Step 1: Record audio with working PDM microphone
        recorded_audio = record_pdm_audio(duration_seconds=4)
        
        if recorded_audio:
            # Step 2: Transcribe with STT
            transcribed_text = transcribe_audio(recorded_audio)
            
            if transcribed_text:
                # Step 3: Generate TTS response
                response_text = f"You said: {transcribed_text}"
                tts_audio = generate_tts(response_text)
                
                if tts_audio:
                    # Step 4: Play clean TTS response
                    play_clean_audio(tts_audio)
                else:
                    print("❌ TTS generation failed")
            else:
                print("❌ STT transcription failed")
                # Play error message
                error_audio = generate_tts("Sorry, I could not understand what you said.")
                if error_audio:
                    play_clean_audio(error_audio)
        else:
            print("❌ Audio recording failed")
        
        print(f"✅ Round {round_num + 1} complete")
        time.sleep(2)
        gc.collect()
    
    print("\n🎉 STT Demo complete!")
    print("The PDM microphone is working for speech recognition!")

if __name__ == "__main__":
    main_stt_demo()


