import network
import urequests
import time
import machine
import json
import gc
import math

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
I2S_BCLK = 48      # Speaker pins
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

def test_speaker_with_tone():
    """Test speaker with a loud tone first"""
    print("🔊 Testing speaker with loud tone...")
    
    try:
        i2s_out = machine.I2S(1,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Generate a loud 1000Hz tone for 2 seconds
        tone_data = bytearray()
        for i in range(32000):  # 2 seconds at 16kHz
            sample = int(20000 * math.sin(2 * math.pi * 1000 * i / 16000))  # Loud tone
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        print("🔊 Playing LOUD test tone...")
        i2s_out.write(tone_data)
        time.sleep(2.5)
        i2s_out.deinit()
        
        print("✅ Speaker test complete - did you hear the tone?")
        return True
        
    except Exception as e:
        print(f"❌ Speaker test failed: {e}")
        return False

def record_pdm_audio(duration_seconds=3):
    """Record audio using PDM microphone"""
    print(f"🎤 Recording {duration_seconds} seconds...")
    print("Speak loudly and clearly!")
    
    try:
        i2s_mic = machine.I2S(0,
                             sck=machine.Pin(PDM_CLK_PIN),
                             ws=machine.Pin(PDM_CLK_PIN),
                             sd=machine.Pin(PDM_DATA_PIN),
                             mode=machine.I2S.RX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=4096)
        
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
                
                if bytes_recorded % 16000 == 0:
                    print(".", end="")
            
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 2) * 1000:
                break
        
        i2s_mic.deinit()
        print(f"\n✅ Recording complete: {bytes_recorded} bytes")
        
        # Audio analysis
        if bytes_recorded >= 100:
            max_amp = 0
            for i in range(0, min(2000, bytes_recorded), 2):
                if i + 1 < bytes_recorded:
                    sample = abs(int.from_bytes(audio_buffer[i:i+2], 'little', True))
                    max_amp = max(max_amp, sample)
            
            print(f"📊 Max audio level: {max_amp}")
        
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording failed: {e}")
        return None

def transcribe_audio_fixed(audio_data):
    """Transcribe audio with correct STT parameters"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        body = bytearray()
        
        # Add model_id field (this was missing!)
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="model_id"\r\n\r\n'.encode())
        body.extend('whisper-1\r\n'.encode())
        
        # Add audio file
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="recording.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(audio_data)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        print("📤 Sending to STT...")
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        print(f"📥 STT Response: {response.status_code}")
        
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

def generate_tts(text):
    """Generate TTS response"""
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

def play_loud_audio(audio_data):
    """Play TTS audio with amplification to make it louder"""
    if not audio_data:
        return False
    
    try:
        print("🔊 Playing LOUD TTS response...")
        
        # Amplify the audio data
        amplified_data = bytearray()
        for i in range(0, len(audio_data), 2):
            if i + 1 < len(audio_data):
                sample = int.from_bytes(audio_data[i:i+2], 'little', True)
                # Amplify by 3x with overflow protection
                amplified_sample = max(-32767, min(32767, sample * 3))
                amplified_data.extend(amplified_sample.to_bytes(2, 'little', True))
        
        # Setup I2S for playback
        i2s_out = machine.I2S(1,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play amplified audio
        chunk_size = 512
        for i in range(0, len(amplified_data), chunk_size):
            chunk = amplified_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(2)
        i2s_out.deinit()
        print("✅ LOUD TTS playback complete")
        return True
        
    except Exception as e:
        print(f"❌ TTS playback error: {e}")
        return False

def main():
    print("=== LOUD STT Demo ===")
    print("Testing speaker first, then STT with loud playback")
    print()
    
    if not connect_wifi():
        return
    
    # Test speaker first
    print("\n🔊 Step 1: Testing speaker...")
    if not test_speaker_with_tone():
        print("❌ Speaker test failed - check hardware")
        return
    
    input_msg = input("\nDid you hear the loud tone? (y/n): ")
    if input_msg.lower() != 'y':
        print("❌ Speaker not working - stopping demo")
        return
    
    print("\n🎬 Step 2: Starting STT demo with loud playback...")
    
    for round_num in range(2):
        print(f"\n--- Round {round_num + 1} ---")
        
        # Record audio
        recorded_audio = record_pdm_audio(duration_seconds=3)
        
        if recorded_audio:
            # Transcribe
            transcribed_text = transcribe_audio_fixed(recorded_audio)
            
            if transcribed_text:
                # Generate response
                response_text = f"You said: {transcribed_text}"
                tts_audio = generate_tts(response_text)
                
                if tts_audio:
                    # Play LOUD
                    play_loud_audio(tts_audio)
                else:
                    print("❌ TTS failed")
            else:
                print("❌ STT failed - trying error message")
                error_audio = generate_tts("I could not understand what you said. Please speak louder.")
                if error_audio:
                    play_loud_audio(error_audio)
        else:
            print("❌ Recording failed")
        
        print(f"✅ Round {round_num + 1} complete")
        time.sleep(1)
        gc.collect()
    
    print("\n🎉 Demo complete!")

if __name__ == "__main__":
    main()


