#include <Arduino.h>
#include <ESPNowCam.h>
#include <drivers/CamXiao.h>
#include <esp_wifi.h>

const uint8_t macRecv[6] = {0x10, 0x20, 0xBA, 0x4D, 0xDA, 0x88};

CamXiao Camera;
ESPNowCam radio;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Reduce CPU frequency to run cooler
  setCpuFrequencyMhz(160);

  if (psramFound()) {
    Serial.printf("PSRAM size: %dMB\n", esp_spiram_get_size() / 1048576);
  }

  radio.setTarget(macRecv);
  radio.setChannel(1);
  if (!radio.init()) {
    Serial.println("Radio init failed");
    ESP.restart();
  }

  // Reduce transmit power to run cooler
  esp_wifi_set_max_tx_power(40);

  Serial.println("Radio OK");

  // Camera config
  Camera.config.pixel_format = PIXFORMAT_JPEG;
  Camera.config.frame_size   = FRAMESIZE_QVGA;
  Camera.config.jpeg_quality = 8;   // better image quality
  Camera.config.fb_count     = 2;
  Camera.config.grab_mode    = CAMERA_GRAB_LATEST;

  if (!Camera.begin()) {
    Serial.println("Camera init failed");
    ESP.restart();
  }
  Serial.println("Camera OK — streaming...");

  // Flip camera image
  sensor_t* s = esp_camera_sensor_get();
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
}

void loop() {
  if (Camera.get()) {
    uint8_t* jpg    = Camera.fb->buf;
    size_t   jpgLen = Camera.fb->len;

    if (Camera.fb->format != PIXFORMAT_JPEG) {
      uint8_t* out_jpg = nullptr;
      size_t   out_len = 0;
      frame2jpg(Camera.fb, 8, &out_jpg, &out_len);
      radio.sendData(out_jpg, out_len);
      free(out_jpg);
    } else {
      radio.sendData(jpg, jpgLen);
    }

    Camera.free();
    delay(10); // small breath to reduce heat
  }
}