# Fixed STT→TTS→SFX Demo with proper file upload for MicroPython
# Working audio recording and LOUD playback

import network
import urequests as requests
import ujson as json
import time
import gc
from machine import I2S, Pin
import binascii

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"

# T-Watch S3 I2S Audio Configuration
I2S_SCK_PIN = 41
I2S_WS_PIN = 42
I2S_SD_PIN = 2
I2S_MIC_PIN = 1

def connect_wifi():
    print("=== CONNECTING TO WIFI ===")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        print(f"Connecting to: {WIFI_SSID}")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        timeout = 20
        while not wlan.isconnected() and timeout > 0:
            print(f"Waiting... ({timeout}s)")
            time.sleep(1)
            timeout -= 1
    
    if wlan.isconnected():
        print(f"✅ WiFi connected! IP: {wlan.ifconfig()[0]}")
        return True
    else:
        print("❌ WiFi connection failed!")
        return False

def setup_audio():
    """Setup I2S audio for T-Watch S3"""
    print("🔊 Setting up audio system...")
    try:
        audio_out = I2S(
            0,
            sck=Pin(I2S_SCK_PIN),
            ws=Pin(I2S_WS_PIN), 
            sd=Pin(I2S_SD_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.STEREO,
            rate=44100,
            ibuf=40000
        )
        print("✅ Audio output initialized")
        return audio_out
    except Exception as e:
        print(f"❌ Audio setup failed: {e}")
        return None

def play_audio_data(audio_out, audio_data):
    """Play audio data through I2S with volume boost"""
    if not audio_out:
        print("❌ No audio output device")
        return False
        
    try:
        print(f"🔊 Playing audio: {len(audio_data)} bytes")
        
        # Skip WAV header if present (first 44 bytes)
        if audio_data[:4] == b'RIFF':
            print("📄 Skipping WAV header")
            audio_data = audio_data[44:]
        
        # Convert mono to stereo and amplify
        boosted_audio = bytearray()
        for i in range(0, len(audio_data), 2):
            if i + 1 < len(audio_data):
                # Get 16-bit sample
                sample = int.from_bytes(audio_data[i:i+2], 'little', True)
                # Amplify by 4x with clipping protection
                sample = max(-32768, min(32767, sample * 4))
                sample_bytes = sample.to_bytes(2, 'little', True)
                # Duplicate for stereo
                boosted_audio.extend(sample_bytes)
                boosted_audio.extend(sample_bytes)
        
        # Write to I2S in chunks
        chunk_size = 1024
        for i in range(0, len(boosted_audio), chunk_size):
            chunk = boosted_audio[i:i+chunk_size]
            audio_out.write(chunk)
            time.sleep_ms(10)  # Small delay between chunks
        
        # Wait for playback
        time.sleep(len(audio_data) / (44100 * 2))
        
        print("✅ Audio playback complete")
        return True
        
    except Exception as e:
        print(f"❌ Audio playback failed: {e}")
        return False

def record_audio_for_stt():
    """Record audio from T-Watch S3 microphone"""
    print("🎤 Recording audio for STT...")
    try:
        audio_in = I2S(
            1,
            sck=Pin(I2S_SCK_PIN),
            ws=Pin(I2S_WS_PIN),
            sd=Pin(I2S_MIC_PIN),
            mode=I2S.RX,
            bits=16,
            format=I2S.MONO,
            rate=16000,
            ibuf=20000
        )
        
        print("🎤 Recording 3 seconds... SPEAK LOUDLY!")
        
        # Record audio
        samples_to_read = 16000 * 3 * 2  # 3 seconds of 16-bit audio
        audio_data = bytearray(samples_to_read)
        audio_in.readinto(audio_data)
        
        audio_in.deinit()
        
        print(f"✅ Recorded {len(audio_data)} bytes")
        return bytes(audio_data)
        
    except Exception as e:
        print(f"❌ Recording failed: {e}")
        return None

def create_wav_file(audio_data, sample_rate=16000):
    """Create complete WAV file with header"""
    data_size = len(audio_data)
    
    # WAV header
    header = bytearray(44)
    header[0:4] = b'RIFF'
    header[4:8] = (data_size + 36).to_bytes(4, 'little')
    header[8:12] = b'WAVE'
    header[12:16] = b'fmt '
    header[16:20] = (16).to_bytes(4, 'little')
    header[20:22] = (1).to_bytes(2, 'little')   # PCM
    header[22:24] = (1).to_bytes(2, 'little')   # Mono
    header[24:28] = sample_rate.to_bytes(4, 'little')
    header[28:32] = (sample_rate * 2).to_bytes(4, 'little')  # Byte rate
    header[32:34] = (2).to_bytes(2, 'little')   # Block align
    header[34:36] = (16).to_bytes(2, 'little')  # Bits per sample
    header[36:40] = b'data'
    header[40:44] = data_size.to_bytes(4, 'little')
    
    return bytes(header) + audio_data

def create_multipart_form_data(wav_data, boundary="----MicroPythonFormBoundary"):
    """Create multipart/form-data for file upload"""
    
    # Create multipart body
    body = bytearray()
    
    # Add file field
    body.extend(f'--{boundary}\r\n'.encode())
    body.extend(b'Content-Disposition: form-data; name="audio"; filename="recording.wav"\r\n')
    body.extend(b'Content-Type: audio/wav\r\n')
    body.extend(b'\r\n')
    body.extend(wav_data)
    body.extend(f'\r\n--{boundary}--\r\n'.encode())
    
    return bytes(body), f'multipart/form-data; boundary={boundary}'

def test_stt_with_recording():
    """Test STT with actual recording and proper file upload"""
    print("\n=== STT TEST WITH REAL RECORDING ===")
    
    # Record audio
    audio_data = record_audio_for_stt()
    if not audio_data:
        return False, "No audio recorded"
    
    # Create WAV file
    wav_data = create_wav_file(audio_data)
    print(f"📄 Created WAV file: {len(wav_data)} bytes")
    
    # Create multipart form data
    form_data, content_type = create_multipart_form_data(wav_data)
    
    # Send to STT API
    url = "https://api.elevenlabs.io/v1/speech-to-text"
    headers = {
        'xi-api-key': ELEVENLABS_API_KEY,
        'Content-Type': content_type
    }
    
    print(f"🔗 STT URL: {url}")
    print(f"📤 Sending multipart form: {len(form_data)} bytes")
    
    try:
        response = requests.post(url, headers=headers, data=form_data)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            transcript = result.get('text', 'No transcript found')
            print(f"✅ STT SUCCESS: '{transcript}'")
            return True, transcript
        else:
            error_text = response.text[:300]
            print(f"❌ STT FAILED: {response.status_code}")
            print(f"Error: {error_text}")
            return False, f"HTTP {response.status_code}"
            
    except Exception as e:
        print(f"❌ STT Exception: {e}")
        return False, str(e)
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def test_tts_with_playback(text, audio_out):
    """Generate TTS and play with loud volume"""
    print(f"\n=== TTS TEST: '{text}' ===")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": text,
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.75
        }
    })
    
    try:
        print("🌐 Generating TTS...")
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ TTS SUCCESS: {len(audio_data)} bytes")
            play_audio_data(audio_out, audio_data)
            return True
        else:
            print(f"❌ TTS FAILED: {response.status_code}")
            return False
            
    except Exception as e:
        print(f"❌ TTS Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass

def test_sfx_with_playback(prompt, audio_out):
    """Generate SFX and play"""
    print(f"\n=== SFX TEST: '{prompt}' ===")
    
    url = "https://api.elevenlabs.io/v1/sound-generation"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": f"Sound effects for: {prompt}",
        "duration_seconds": 3,
        "prompt_influence": 0.3
    })
    
    try:
        print("🌐 Generating SFX...")
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ SFX SUCCESS: {len(audio_data)} bytes")
            play_audio_data(audio_out, audio_data)
            return True
        else:
            print(f"❌ SFX FAILED: {response.status_code}")
            return False
            
    except Exception as e:
        print(f"❌ SFX Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass

def main():
    print("=== FIXED STT→TTS→SFX DEMO ===")
    print("With proper file upload and LOUD audio!")
    
    if not connect_wifi():
        return
    
    audio_out = setup_audio()
    if not audio_out:
        return
    
    print("\n" + "="*50)
    print("🎤 STEP 1: Record and transcribe speech")
    
    stt_success, transcript = test_stt_with_recording()
    
    if stt_success and transcript and transcript.strip():
        print(f"📝 Transcribed: '{transcript}'")
        
        print("\n🗣️ STEP 2: Convert back to speech")
        test_tts_with_playback(transcript, audio_out)
        
        print("\n🎵 STEP 3: Generate sound effects")
        test_sfx_with_playback(transcript, audio_out)
        
        print("\n🎉 COMPLETE STT→TTS→SFX PIPELINE SUCCESS!")
    else:
        print("❌ STT failed, testing with sample audio...")
        test_tts_with_playback("Hello, this is a volume test", audio_out)
        test_sfx_with_playback("thunder and lightning", audio_out)
    
    # Cleanup
    if audio_out:
        audio_out.deinit()
    
    print("\n=== DEMO COMPLETE ===")

if __name__ == "__main__":
    main()