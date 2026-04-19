# Post-Quantum Secure Edge Digital Twin Framework for ESP32-CAM Traffic Violation Evidence Transmission Using PQC

## Marvelous Title
**Quantum-Safe Edge Vision: ESP32-CAM Digital Twin for Secure Traffic Violation Evidence with CRYSTALS-Kyber, TinyML, and MQTT**

## 350-Character Description
A full-stack, quantum-secure edge-to-cloud system for traffic violation evidence using ESP32-CAM. Integrates CRYSTALS-Kyber KEM, SHA-256, ChaCha20-Poly1305, and MQTT for secure, authenticated image transfer. Features Edge Impulse digital twin pipeline with cascaded TinyML models for rider and helmet detection.

---

## Table of Contents
- [Project Overview](#project-overview)
- [System Architecture](#system-architecture)
- [Hardware and Software Stack](#hardware-and-software-stack)
- [Edge AI Models](#edge-ai-models)
- [Security Stack](#security-stack)
- [Cloud Subscriber](#cloud-subscriber)
- [Directory Structure](#directory-structure)
- [Setup & Usage](#setup--usage)
- [Testing](#testing)
- [References](#references)
- [Contributors](#contributors)

---

## Project Overview
This project presents a **conference-grade, end-to-end secure edge vision system** for traffic violation monitoring, designed for the ESP32-CAM platform. It leverages post-quantum cryptography (CRYSTALS-Kyber), authenticated encryption (ChaCha20-Poly1305), and a digital twin pipeline (Edge Impulse) to ensure secure, reliable, and efficient evidence transmission from edge to cloud, even over untrusted MQTT brokers.

**Key Features:**
- Quantum-resistant session establishment (CRYSTALS-Kyber KEM)
- SHA-256 for session key derivation and integrity
- ChaCha20-Poly1305 for authenticated encryption
- MQTT for lightweight, event-driven, untrusted transport
- Edge Impulse digital twin pipeline with cascaded TinyML models (rider detection, helmet classification)
- Fully reproducible, memory-aware, and latency-optimized for ESP32-CAM

---

## System Architecture
The system consists of six main nodes:
1. **Edge Device Node (ESP32-CAM):** Captures images, runs TinyML models for rider and helmet detection, applies violation logic, and encrypts evidence.
2. **Digital Twin Node (Edge Impulse):** Provides model training, quantization, and deployment artifacts for both models.
3. **PQC Session Manager Node (Server-side):** Provisions Kyber key pairs and manages session key exchange.
4. **Edge Crypto Node (ESP32-CAM firmware):** Derives session key, encrypts image data with ChaCha20-Poly1305, appends integrity metadata.
5. **Untrusted MQTT Broker Node:** Relays only encrypted payloads and key exchange messages.
6. **Cloud Subscriber Node:** Decrypts, reconstructs, and logs evidence, verifying integrity.

**CIA Triad Enforcement:**
- **Confidentiality:** Kyber KEM + ChaCha20-Poly1305
- **Integrity:** Poly1305 tag + SHA-256 hash
- **Availability:** Lightweight sequential inference, low-overhead key exchange, MQTT QoS

---

## Hardware and Software Stack
- **Hardware:** AI Thinker ESP32-CAM, PSRAM enabled
- **Firmware:** PlatformIO, Arduino framework
- **Libraries:**
  - [Edge Impulse SDK](https://docs.edgeimpulse.com/reference#inferencing-sdk)
  - PubSubClient (MQTT)
  - Crypto (rweather)
  - esp32-camera
- **Python Cloud Subscriber:**
  - paho-mqtt
  - cryptography (ChaCha20Poly1305)
  - oqs, kyber_py (for Kyber KEM)

---

## Edge AI Models
- **Rider Detection Model:**
  - FOMO object detector, high recall, quantized INT8, small input size
- **Helmet Classification Model:**
  - MobileNetV2 backbone, transfer learning, high precision, quantized INT8
- **Sequential Execution:**
  - Rider bounding box → ROI for helmet classifier
  - Ensures memory feasibility on ESP32-CAM

---

## Security Stack
1. **CRYSTALS-Kyber KEM:** Quantum-safe session key establishment
2. **SHA-256:** Session key derivation, evidence hash
3. **ChaCha20-Poly1305:** AEAD encryption for image chunks
4. **MQTT:** Untrusted broker, encrypted payloads only

---

## Cloud Subscriber
- Listens for session key and encrypted image chunks
- Decrypts using ChaCha20-Poly1305
- Reconstructs and stores evidence images
- Verifies integrity with SHA-256

---

## Directory Structure
```
PQC/
├── platformio.ini                # PlatformIO project config
├── src/                          # Main firmware source (ESP32)
│   ├── main.cpp                  # Main application logic
│   └── helmet_classifier.h       # Helmet classifier TFLite model
├── include/                      # Project header files
├── lib/                          # Project-specific libraries
│   └── Smart_Traffic_Violation_System_Optimized_Rider_Only_inferencing/
│       ├── src/                  # Edge Impulse SDK, model headers
│       └── ...                   # Model files, examples
├── PYQ_Subscriber/               # Python cloud subscriber
│   ├── decrypt_subscriber.py     # Decrypts and reconstructs images
│   ├── kyber_keygen_example.py   # Kyber KEM keygen example
│   ├── kyber_session_key_manager.py # Session key manager
│   └── session_key_info.txt      # Session key info
├── test/                         # PlatformIO test runner
├── data/                         # Data files (if any)
├── Key_Papers/                   # Key reference papers
├── Additional_Papers/            # Additional references
├── Conference Template/          # Paper template (LaTeX, IEEEtran)
└── README.md                     # This file
```

---

## Setup & Usage
### ESP32-CAM Firmware
1. **Install PlatformIO** (VSCode recommended)
2. **Clone this repo:**
   ```
   git clone https://github.com/Kevinbose/Post-Quantum-Secure-Edge-Digital-Twin-Framework-for-Traffic-Violation-Transmission-Using-PQC-.git
   cd Post-Quantum-Secure-Edge-Digital-Twin-Framework-for-Traffic-Violation-Transmission-Using-PQC-
   ```
3. **Configure WiFi and MQTT broker in `src/main.cpp`**
4. **Build and upload:**
   ```
   pio run --target upload
   ```
5. **Monitor serial output:**
   ```
   pio device monitor
   ```

### Cloud Subscriber (Python)
1. **Install dependencies:**
   ```
   pip install paho-mqtt cryptography oqs kyber_py
   ```
2. **Run the subscriber:**
   ```
   python PYQ_Subscriber/decrypt_subscriber.py
   ```

---

## Testing
- Unit tests for firmware: see `test/` directory and PlatformIO docs
- Model validation: see Edge Impulse project and exported model files
- Security validation: see Python scripts for Kyber KEM and ChaCha20-Poly1305

---

## References
- See `Key_Papers/` and `Additional_Papers/` for all referenced works
- [Edge Impulse SDK Documentation](https://docs.edgeimpulse.com/reference#inferencing-sdk)
- [PlatformIO Documentation](https://docs.platformio.org/)

---

## Contributors
- Kevin Bose J (VIT Chennai)
- Joseph Shalom A (VIT Chennai)
- Jai Vinita L (VIT Chennai)

---

## License
- See individual library and SDK licenses in `lib/` and `src/`
- Project code: Apache 2.0 (see Edge Impulse SDK)

---

## Conference
This work was submitted to a Dubai conference as a demonstration of a scalable, quantum-secure, edge-to-cloud digital twin framework for traffic violation evidence transmission.

---

## Contact
For questions, contact kevinbose.j2023@vitstudent.ac.in
