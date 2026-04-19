import paho.mqtt.client as mqtt
from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305
import sys
import os

broker_ip = "10.35.32.37"
port = 1883

chacha_key = None
output_file = "received_image.jpg"

# Clear previous file
with open(output_file, "wb") as f:
    pass
print(f"[INFO] Output file '{output_file}' cleared")

# ===== Update key from received hex =====
def update_key(hex_key):
    global chacha_key
    print("\n[KEY] Received session key update")
    print(f"[KEY] Raw hex: {hex_key}")
    try:
        chacha_key = bytes.fromhex(hex_key)
        print(f"[KEY] New key (hex): {chacha_key.hex()}")
        print(f"[KEY] Key length: {len(chacha_key)} bytes (expected 32)")
    except Exception as e:
        print(f"[KEY] ERROR: Invalid key format: {e}")

# ===== Decrypt message =====
def decrypt_message(hex_data):
    global chacha_key
    print("\n[DECRYPT] Received encrypted chunk")
    print(f"[DECRYPT] Hex data length: {len(hex_data)} chars")

    if chacha_key is None:
        print("[DECRYPT] ERROR: No session key available yet")
        return

    try:
        data = bytes.fromhex(hex_data)
        print(f"[DECRYPT] Binary data length: {len(data)} bytes")

        nonce = data[:12]
        ciphertext = data[12:-16]
        tag = data[-16:]

        print(f"[DECRYPT] Nonce (hex): {nonce.hex()}")
        print(f"[DECRYPT] Ciphertext length: {len(ciphertext)} bytes")
        print(f"[DECRYPT] Tag (hex): {tag.hex()}")

        cipher = ChaCha20Poly1305(chacha_key)
        plaintext = cipher.decrypt(nonce, ciphertext + tag, None)

        print(f"[DECRYPT] Decryption successful, plaintext length: {len(plaintext)} bytes")

        # Append to file
        with open(output_file, "ab") as f:
            f.write(plaintext)
        print(f"[DECRYPT] Appended {len(plaintext)} bytes to '{output_file}'")

        # Check total file size
        total_size = os.path.getsize(output_file)
        print(f"[DECRYPT] Total file size now: {total_size} bytes")

    except Exception as e:
        print(f"[DECRYPT] ERROR: {e}")

# ===== MQTT Events =====
def on_connect(client, userdata, flags, rc):
    print("[MQTT] Connected with result code " + str(rc))
    if rc == 0:
        print("[MQTT] Subscribing to topics: sensor/nohelmet, pqc/session_key")
        client.subscribe("sensor/nohelmet")
        client.subscribe("pqc/session_key")
    else:
        print(f"[MQTT] Connection failed, rc={rc}")

def on_message(client, userdata, msg):
    topic = msg.topic
    payload = msg.payload
    print(f"\n[MQTT] Message received on topic '{topic}'")
    print(f"[MQTT] Payload length: {len(payload)} bytes")

    if topic == "pqc/session_key":
        try:
            hex_str = payload.decode('utf-8')
            update_key(hex_str)
        except UnicodeDecodeError:
            print("[MQTT] ERROR: Session key not valid UTF-8")
    elif topic == "sensor/nohelmet":
        try:
            hex_str = payload.decode('utf-8')
            decrypt_message(hex_str)
        except UnicodeDecodeError:
            print("[MQTT] ERROR: Payload not valid UTF-8")
    else:
        print(f"[MQTT] Ignoring unknown topic: {topic}")

# ===== Start MQTT =====
print("[MAIN] Starting MQTT subscriber")
print(f"[MAIN] Broker: {broker_ip}:{port}")
client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

try:
    client.connect(broker_ip, port, 60)
    print("[MAIN] Connection initiated, entering loop...")
    client.loop_forever()
except Exception as e:
    print(f"[MAIN] Connection error: {e}")
    sys.exit(1)