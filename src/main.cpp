// #include <Arduino.h>

// void setup() {
//   Serial.begin(115200);
//   delay(3000);
//   Serial.println("ESP32-CAM running!");
// }

// void loop() {
//   Serial.println("Alive...");
//   delay(2000);
// }

//-------------------------------
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <SPIFFS.h>
#include <esp_heap_caps.h>

#include "esp_camera.h"
#include "edge-impulse-sdk/dsp/image/image.hpp"

/* Rider model */
#include "../lib/Smart_Traffic_Violation_System_Optimized_Rider_Only_inferencing/src/Smart_Traffic_Violation_System_Optimized_Rider_Only_inferencing.h"

/* Helmet classifier */
#include "helmet_classifier.h"

#include "edge-impulse-sdk/tensorflow/lite/micro/all_ops_resolver.h"
#include "edge-impulse-sdk/tensorflow/lite/micro/micro_error_reporter.h"
#include "edge-impulse-sdk/tensorflow/lite/micro/micro_interpreter.h"
#include "edge-impulse-sdk/tensorflow/lite/schema/schema_generated.h"

#define EI_USE_PSRAM 1
#define EI_CLASSIFIER_TFLITE_LOAD_FROM_FLASH 1

/* WiFi */
const char* ssid = "vivo X90";
const char* pass = "012345678";

/* MQTT */
const char* broker = "10.35.32.37";
const int brokerPort = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

/* Image buffer */
uint8_t *raw_rgb = NULL;
int raw_width = 320;
int raw_height = 240;

/* ===== HELMET MODEL ===== */

constexpr int TENSOR_ARENA_SIZE = 60 * 1024;

uint8_t *tensor_arena;

tflite::MicroErrorReporter micro_error_reporter;
tflite::ErrorReporter* error_reporter = &micro_error_reporter;

const tflite::Model* helmet_model = nullptr;
tflite::MicroInterpreter* helmet_interpreter = nullptr;

TfLiteTensor* helmet_input = nullptr;
TfLiteTensor* helmet_output = nullptr;

/* ====================================================== */

void setupWifi()
{
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
}

/* ====================================================== */

bool loadImage()
{
  File file = SPIFFS.open("/sample.jpg");

  if (!file) return false;

  size_t jpegSize = file.size();

  uint8_t *jpegBuf = (uint8_t*)ps_malloc(jpegSize);

  file.read(jpegBuf, jpegSize);
  file.close();

  raw_rgb = (uint8_t*)ps_malloc(320*240*3);

  bool ok = fmt2rgb888(jpegBuf, jpegSize, PIXFORMAT_JPEG, raw_rgb);

  free(jpegBuf);

  return ok;
}

/* ====================================================== */
/* RIDER DETECTION                                        */
/* ====================================================== */

bool detectRider()
{
  ei_impulse_handle_t handle = impulse_handle_923244_1;

  const ei_impulse_t *impulse = handle.impulse;

  int in_w = impulse->input_width;
  int in_h = impulse->input_height;

  size_t in_pixels = in_w * in_h * 3;

  uint8_t *resized = (uint8_t*)ps_malloc(in_pixels);

  ei::image::processing::crop_and_interpolate_rgb888(
      raw_rgb,
      raw_width,
      raw_height,
      resized,
      in_w,
      in_h);

  static uint8_t *g_resized;
  g_resized = resized;

  auto get_data = [](size_t offset, size_t length, float *out_ptr)
  {
    for (size_t i = 0; i < length; i++)
    {
      out_ptr[i] = g_resized[offset+i];
    }
    return 0;
  };

  signal_t signal;
  signal.total_length = in_pixels;
  signal.get_data = get_data;

  ei_impulse_result_t result;

  run_classifier(&handle,&signal,&result,false);

  bool detected=false;

  for(size_t i=0;i<result.bounding_boxes_count;i++)
  {
    auto &bb=result.bounding_boxes[i];

    if(bb.value>0.6 && strcmp(bb.label,"rider")==0)
    {
      detected=true;
    }
  }

  free(resized);

  return detected;
}

/* ====================================================== */
/* HELMET CLASSIFIER                                      */
/* ====================================================== */

bool detectHelmet()
{
  int w=96;
  int h=96;

  uint8_t *resized=(uint8_t*)ps_malloc(w*h*3);

  ei::image::processing::crop_and_interpolate_rgb888(
      raw_rgb,
      raw_width,
      raw_height,
      resized,
      w,
      h);

  for(int i=0;i<w*h*3;i++)
  {
    helmet_input->data.int8[i] = resized[i] - 128;
  }

  free(resized);

  if(helmet_interpreter->Invoke()!=kTfLiteOk)
  {
    Serial.println("Helmet inference failed");
    return true;
  }

  int8_t helmet_score = helmet_output->data.int8[0];
  int8_t nohelmet_score = helmet_output->data.int8[1];

  Serial.printf("Helmet:%d  NoHelmet:%d\n",helmet_score,nohelmet_score);

  return (helmet_score > nohelmet_score);
}

/* ====================================================== */

void setup()
{
  Serial.begin(115200);

  setupWifi();

  client.setServer(broker,brokerPort);

  SPIFFS.begin(true);

  loadImage();

  /* Initialize Helmet Model */

  helmet_model = tflite::GetModel(helmet_classifier_tflite);

  static tflite::AllOpsResolver resolver;

  tensor_arena = (uint8_t*)ps_malloc(TENSOR_ARENA_SIZE);
  if (tensor_arena == NULL) {
    Serial.println("Failed to allocate PSRAM for Helmet Arena!");
  }

  helmet_interpreter = new tflite::MicroInterpreter(
      helmet_model,
      resolver,
      tensor_arena,
      TENSOR_ARENA_SIZE,
      nullptr,
      nullptr
  );

  if (helmet_interpreter->AllocateTensors(true) != kTfLiteOk)
  {
    Serial.println("Tensor allocation failed");
    while(1);
  }

  helmet_input = helmet_interpreter->input(0);
  helmet_output = helmet_interpreter->output(0);

  Serial.println("Helmet model ready");
}

/* ====================================================== */

void loop()
{
  bool rider = detectRider();

  if(rider)
  {
    bool helmet = detectHelmet();

    if(!helmet)
    {
      Serial.println("NO HELMET DETECTED");

      client.publish("sensor/nohelmet","1");
    }
  }

  delay(3000);
}
//-------------------------------------------------------------

// #include <Arduino.h>
// #include <WiFi.h>
// #include <PubSubClient.h>
// #include "esp_camera.h"

// #include <Crypto.h>
// #include <ChaChaPoly.h>

// #include <cstring>

// /* ===== Edge Impulse Models ===== */

// #include "../lib/Smart_Traffic_Violation_System_Optimized_Rider_Only_inferencing/src/Smart_Traffic_Violation_System_Optimized_Rider_Only_inferencing.h"
// #include "../lib/Smart_Traffic_Violation_System_Optimized_Helmet_classifier_inferencing/src/Smart_Traffic_Violation_System_Optimized_Helmet_classifier_inferencing.h"

// /* ===== WiFi ===== */

// const char* ssid = "vivo X90";
// const char* pass = "012345678";

// /* ===== MQTT ===== */

// const char* broker = "10.178.90.37";
// const int brokerPort = 1883;

// WiFiClient espClient;
// PubSubClient client(espClient);

// /* ===== Session Key ===== */

// byte chacha_key[32] = {
//   0x10,0x22,0x33,0x44,0x55,0x66,0x77,0x88,
//   0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff,0x01,
//   0x21,0x32,0x43,0x54,0x65,0x76,0x87,0x98,
//   0xa9,0xba,0xcb,0xdc,0xed,0xfe,0x0f,0x11
// };

// bool keyReady = false;

// /* ===== Camera Pin Map (AI Thinker) ===== */

// #define PWDN_GPIO_NUM     32
// #define RESET_GPIO_NUM    -1
// #define XCLK_GPIO_NUM      0
// #define SIOD_GPIO_NUM     26
// #define SIOC_GPIO_NUM     27

// #define Y9_GPIO_NUM       35
// #define Y8_GPIO_NUM       34
// #define Y7_GPIO_NUM       39
// #define Y6_GPIO_NUM       36
// #define Y5_GPIO_NUM       21
// #define Y4_GPIO_NUM       19
// #define Y3_GPIO_NUM       18
// #define Y2_GPIO_NUM        5

// #define VSYNC_GPIO_NUM    25
// #define HREF_GPIO_NUM     23
// #define PCLK_GPIO_NUM     22

// /* ============================================================ */
// /* SESSION KEY UPDATE */
// /* ============================================================ */

// void updateKeyFromHex(String hex) {

//   if(hex.length() != 64) return;

//   for(int i=0;i<32;i++){

//     String byteString = hex.substring(i*2,i*2+2);
//     chacha_key[i] = (byte) strtol(byteString.c_str(),NULL,16);
//   }

//   keyReady = true;

//   Serial.println("Session key updated");
// }

// /* ============================================================ */
// /* MQTT CALLBACK */
// /* ============================================================ */

// void callback(char* topic, byte* payload, unsigned int length){

//   String msg;

//   for(int i=0;i<length;i++)
//     msg += (char)payload[i];

//   if(String(topic) == "pqc/session_key")
//       updateKeyFromHex(msg);
// }

// /* ============================================================ */
// /* WIFI */
// /* ============================================================ */

// void setupWifi(){

//   Serial.println("Connecting WiFi");

//   WiFi.begin(ssid,pass);

//   while(WiFi.status()!=WL_CONNECTED){

//     delay(500);
//     Serial.print(".");
//   }

//   Serial.println("\nWiFi connected");
// }

// /* ============================================================ */
// /* MQTT RECONNECT */
// /* ============================================================ */

// void reconnect(){

//   while(!client.connected()){

//     Serial.print("Connecting MQTT...");

//     if(client.connect("ESP32_Client")){

//       Serial.println("connected");

//       client.subscribe("pqc/session_key");

//     } else {

//       Serial.println("retrying...");
//       delay(5000);
//     }
//   }
// }

// /* ============================================================ */
// /* CAMERA INIT */
// /* ============================================================ */

// void setupCamera(){

//   camera_config_t config;

//   config.ledc_channel = LEDC_CHANNEL_0;
//   config.ledc_timer = LEDC_TIMER_0;

//   config.pin_d0 = Y2_GPIO_NUM;
//   config.pin_d1 = Y3_GPIO_NUM;
//   config.pin_d2 = Y4_GPIO_NUM;
//   config.pin_d3 = Y5_GPIO_NUM;
//   config.pin_d4 = Y6_GPIO_NUM;
//   config.pin_d5 = Y7_GPIO_NUM;
//   config.pin_d6 = Y8_GPIO_NUM;
//   config.pin_d7 = Y9_GPIO_NUM;

//   config.pin_xclk = XCLK_GPIO_NUM;
//   config.pin_pclk = PCLK_GPIO_NUM;
//   config.pin_vsync = VSYNC_GPIO_NUM;
//   config.pin_href = HREF_GPIO_NUM;

//   config.pin_sscb_sda = SIOD_GPIO_NUM;
//   config.pin_sscb_scl = SIOC_GPIO_NUM;

//   config.pin_pwdn = PWDN_GPIO_NUM;
//   config.pin_reset = RESET_GPIO_NUM;

//   config.xclk_freq_hz = 20000000;

//   config.pixel_format = PIXFORMAT_RGB565;

//   config.frame_size = FRAMESIZE_QQVGA;

//   config.jpeg_quality = 12;

//   config.fb_count = 1;

//   esp_camera_init(&config);

//   Serial.println("Camera ready");
// }

// /* ============================================================ */
// /* CHACHA20 ENCRYPT */
// /* ============================================================ */

// void encryptBuffer(uint8_t *data,int len,char *outputHex){

//     ChaChaPoly chacha;

//     byte nonce[12];
//     byte tag[16];

//     byte ciphertext[512];

//     for(int i=0;i<12;i++)
//       nonce[i] = random(0,255);

//     chacha.clear();

//     chacha.setKey(chacha_key,32);
//     chacha.setIV(nonce,12);

//     chacha.encrypt(ciphertext,data,len);

//     chacha.computeTag(tag,16);

//     int index=0;

//     for(int i=0;i<12;i++)
//         index += sprintf(outputHex+index,"%02X",nonce[i]);

//     for(int i=0;i<len;i++)
//         index += sprintf(outputHex+index,"%02X",ciphertext[i]);

//     for(int i=0;i<16;i++)
//         index += sprintf(outputHex+index,"%02X",tag[i]);

//     outputHex[index]='\0';
// }

// /* ============================================================ */
// /* RIDER DETECTION */
// /* ============================================================ */

// bool detectRider(uint8_t *image){

//   signal_t signal;

//   ei_impulse_result_t result;

//   int err = run_classifier(&signal,&result,false);

//   if(err != EI_IMPULSE_OK) return false;

//   for(size_t i=0;i<result.bounding_boxes_count;i++){

//     if(result.bounding_boxes[i].value > 0.6){

//         if(strcmp(result.bounding_boxes[i].label,"rider")==0){

//             return true;
//         }
//     }
//   }

//   return false;
// }

// /* ============================================================ */
// /* HELMET CLASSIFICATION */
// /* ============================================================ */

// bool detectHelmet(uint8_t *image){

//   signal_t signal;

//   ei_impulse_result_t result;

//   run_classifier(&signal,&result,false);

//   float helmetScore=0;
//   float noHelmetScore=0;

//   for(size_t i=0;i<EI_CLASSIFIER_LABEL_COUNT;i++){

//     if(strcmp(result.classification[i].label,"helmet")==0)
//         helmetScore = result.classification[i].value;

//     if(strcmp(result.classification[i].label,"no_helmet")==0)
//         noHelmetScore = result.classification[i].value;
//   }

//   if(noHelmetScore > 0.7)
//       return false;

//   return true;
// }

// /* ============================================================ */
// /* SETUP */
// /* ============================================================ */

// void setup(){

//   Serial.begin(115200);

//   setupWifi();

//   client.setServer(broker,brokerPort);

//   client.setCallback(callback);

//   setupCamera();
// }

// /* ============================================================ */
// /* LOOP */
// /* ============================================================ */

// void loop(){

//   if(!client.connected())
//       reconnect();

//   client.loop();

//   if(!keyReady) return;

//   camera_fb_t *fb = esp_camera_fb_get();

//   if(!fb) return;

//   bool rider = detectRider(fb->buf);

//   if(rider){

//       bool helmet = detectHelmet(fb->buf);

//       if(!helmet){

//           char encryptedHex[1200];

//           encryptBuffer(fb->buf,256,encryptedHex);

//           client.publish("sensor/nohelmet",encryptedHex);

//           Serial.println("No helmet detected → Image sent");
//       }
//   }

//   esp_camera_fb_return(fb);

//   delay(2000);
// }