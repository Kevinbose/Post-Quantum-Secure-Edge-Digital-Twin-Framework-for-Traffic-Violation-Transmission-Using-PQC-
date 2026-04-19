import os
import time
import hashlib
import paho.mqtt.client as mqtt

# Try Kyber libraries safely
oqs_available = False
kyberpy_available = False

try:
    import oqs
    oqs_available = True
except:
    pass

try:
    from kyber_py.kyber import Kyber512
    kyberpy_available = True
except:
    pass


# ===== CONFIGURATION =====

KEY_ROTATION_INTERVAL = 300   # 5 minutes
KEY_FILE = "session_key.bin"

BROKER = "10.35.32.37"
PORT = 1883

TOPIC_KEY = "pqc/session_key"


# ===== KYBER SHARED SECRET GENERATION =====

def generate_shared_secret():

    shared_secret = None
    method = None

    # Method 1: liboqs (preferred)
    if oqs_available:
        try:

            kem_name = "Kyber512"

            with oqs.KeyEncapsulation(kem_name) as client:

                public_key = client.generate_keypair()

                with oqs.KeyEncapsulation(kem_name) as server:

                    ciphertext, ss_server = server.encap_secret(public_key)

                ss_client = client.decap_secret(ciphertext)

                if ss_client == ss_server:

                    shared_secret = ss_client
                    method = "liboqs Kyber512"
                    return shared_secret, method

        except Exception as e:

            print("liboqs failed:", e)


    # Method 2: kyber-py
    if kyberpy_available:
        try:

            pk, sk = Kyber512.keygen()

            ss_server, ciphertext = Kyber512.encaps(pk)

            ss_client = Kyber512.decaps(sk, ciphertext)

            if ss_server == ss_client:

                shared_secret = ss_server
                method = "kyber-py Kyber512"
                return shared_secret, method

        except Exception as e:

            print("kyber-py failed:", e)


    # Method 3: fallback secure random
    shared_secret = os.urandom(32)
    method = "secure random fallback"

    return shared_secret, method


# ===== DERIVE CHACHA KEY =====

def derive_chacha_key(shared_secret):

    return hashlib.sha256(shared_secret).digest()


# ===== FILE STORAGE =====

def save_key(key):

    with open(KEY_FILE, "wb") as f:
        f.write(key)


# ===== MQTT =====

def publish_key(client, key):

    key_hex = key.hex()

    client.publish(TOPIC_KEY, key_hex)

    print("\nPublished new session key:")
    print(key_hex)


def on_connect(client, userdata, flags, rc):

    if rc == 0:
        print("Kyber Manager connected to MQTT")
    else:
        print("MQTT connection failed")


# ===== MAIN =====

def main():

    client = mqtt.Client()

    client.on_connect = on_connect

    client.connect(BROKER, PORT, 60)

    client.loop_start()

    print("\nKyber Session Key Manager started")
    print("Key rotation interval:", KEY_ROTATION_INTERVAL, "seconds")


    while True:

        shared_secret, method = generate_shared_secret()

        print("\nShared secret generated using:", method)

        chacha_key = derive_chacha_key(shared_secret)

        save_key(chacha_key)

        publish_key(client, chacha_key)

        time.sleep(KEY_ROTATION_INTERVAL)


# ===== ENTRY POINT =====

if __name__ == "__main__":

    main()