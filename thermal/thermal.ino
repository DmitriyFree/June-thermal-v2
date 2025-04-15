#include <Adafruit_MLX90640.h>
#include <TFT_eSPI.h>
#include "tft_setup.h"
#include "GyverFilters.h"
#include <ArduinoBLE.h>
#include <BLECharacteristic.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <WiFi.h>
#include <ArduinoWebsockets.h>
#include <JPEGDEC.h>
#include <Preferences.h>
#include <OneButton.h>


#define SCREENX 240
#define SCREENY 135
#define SIZE_X 32
#define SIZE_Y 24
#define PIXSIZE 5

//common
bool use_imperial = false;
unsigned long modeLastTime = 0;
unsigned long modeCurrentTime = 0;
int text_field_start = SIZE_X * PIXSIZE  + 20;
unsigned long showIpTimer = 0;
float pixels[SIZE_X * SIZE_Y]; // buffer for full frame of temperatures
float smoother_pixels[SIZE_X * SIZE_Y];
float lowTemp = 0;
float highTemp = 30;
float kFast = 1.0;
float kSlow = 0.2;
const int JSON_SIZE = 202;
int wifi_status = WL_IDLE_STATUS;     // the WiFi radio's status
String mode = "thermal";
Adafruit_MLX90640 mlx;
TFT_eSPI tft = TFT_eSPI(SCREENY, SCREENX);
GMedian<20, int> pwr;
String currentFilter;
String filters[] = {"none","2x2","3x3"};
const int numFilters = 3;

//////////FUNCTIONS//////////////

Preferences preferences;
OneButton button35(35, true); // Button connected to pin 35 used to switch metric/imperial
OneButton button0(0, true); // Button connected to pin 0 used to switch filters

String ssid;
String password;

DynamicJsonDocument wifi_credentials(JSON_SIZE);
JPEGDEC jpeg;

using namespace websockets;
WebsocketsServer server;
WebsocketsClient client;

//BLE thingies
BLEService sensorService("fff0");
BLEStringCharacteristic sensorCharacteristic("fff1", BLERead | BLENotify, JSON_SIZE);
BLEDescriptor sensorCharacteristicDescriptor("2901", "Sensor data");
BLEStringCharacteristic WifiCredentialsCharacteristic("fff2", BLERead | BLEWrite | BLEWriteWithoutResponse, 1024);
BLEDescriptor WifiCredentialsCharacteristicDescriptor("2901", "Wifi credentials");

//////////FUNCTIONS//////////////

void switchMeasures() {
  use_imperial = !use_imperial;
  preferences.putBool("use_imperial", use_imperial);
  Serial.println("Setting use_imperial changed to: " + String(use_imperial));
}

void switchFilters() {
  // Find current index
  int index = 0;
  for (int i = 0; i < numFilters; i++) {
    if (filters[i] == currentFilter) {
      index = i;
      break;
    }
  }

  // Move to next filter
  index = (index + 1) % numFilters;
  currentFilter = filters[index];

  preferences.putString("filter", currentFilter);  // use putString for a string value
  Serial.println("Filter changed to: " + currentFilter);
}

const uint16_t camColors[] = {0x480F,
  0x400F, 0x400F, 0x400F, 0x4010, 0x3810, 0x3810, 0x3810, 0x3810, 0x3010, 0x3010,
  0x3010, 0x2810, 0x2810, 0x2810, 0x2810, 0x2010, 0x2010, 0x2010, 0x1810, 0x1810,
  0x1811, 0x1811, 0x1011, 0x1011, 0x1011, 0x0811, 0x0811, 0x0811, 0x0011, 0x0011,
  0x0011, 0x0011, 0x0011, 0x0031, 0x0031, 0x0051, 0x0072, 0x0072, 0x0092, 0x00B2,
  0x00B2, 0x00D2, 0x00F2, 0x00F2, 0x0112, 0x0132, 0x0152, 0x0152, 0x0172, 0x0192,
  0x0192, 0x01B2, 0x01D2, 0x01F3, 0x01F3, 0x0213, 0x0233, 0x0253, 0x0253, 0x0273,
  0x0293, 0x02B3, 0x02D3, 0x02D3, 0x02F3, 0x0313, 0x0333, 0x0333, 0x0353, 0x0373,
  0x0394, 0x03B4, 0x03D4, 0x03D4, 0x03F4, 0x0414, 0x0434, 0x0454, 0x0474, 0x0474,
  0x0494, 0x04B4, 0x04D4, 0x04F4, 0x0514, 0x0534, 0x0534, 0x0554, 0x0554, 0x0574,
  0x0574, 0x0573, 0x0573, 0x0573, 0x0572, 0x0572, 0x0572, 0x0571, 0x0591, 0x0591,
  0x0590, 0x0590, 0x058F, 0x058F, 0x058F, 0x058E, 0x05AE, 0x05AE, 0x05AD, 0x05AD,
  0x05AD, 0x05AC, 0x05AC, 0x05AB, 0x05CB, 0x05CB, 0x05CA, 0x05CA, 0x05CA, 0x05C9,
  0x05C9, 0x05C8, 0x05E8, 0x05E8, 0x05E7, 0x05E7, 0x05E6, 0x05E6, 0x05E6, 0x05E5,
  0x05E5, 0x0604, 0x0604, 0x0604, 0x0603, 0x0603, 0x0602, 0x0602, 0x0601, 0x0621,
  0x0621, 0x0620, 0x0620, 0x0620, 0x0620, 0x0E20, 0x0E20, 0x0E40, 0x1640, 0x1640,
  0x1E40, 0x1E40, 0x2640, 0x2640, 0x2E40, 0x2E60, 0x3660, 0x3660, 0x3E60, 0x3E60,
  0x3E60, 0x4660, 0x4660, 0x4E60, 0x4E80, 0x5680, 0x5680, 0x5E80, 0x5E80, 0x6680,
  0x6680, 0x6E80, 0x6EA0, 0x76A0, 0x76A0, 0x7EA0, 0x7EA0, 0x86A0, 0x86A0, 0x8EA0,
  0x8EC0, 0x96C0, 0x96C0, 0x9EC0, 0x9EC0, 0xA6C0, 0xAEC0, 0xAEC0, 0xB6E0, 0xB6E0,
  0xBEE0, 0xBEE0, 0xC6E0, 0xC6E0, 0xCEE0, 0xCEE0, 0xD6E0, 0xD700, 0xDF00, 0xDEE0,
  0xDEC0, 0xDEA0, 0xDE80, 0xDE80, 0xE660, 0xE640, 0xE620, 0xE600, 0xE5E0, 0xE5C0,
  0xE5A0, 0xE580, 0xE560, 0xE540, 0xE520, 0xE500, 0xE4E0, 0xE4C0, 0xE4A0, 0xE480,
  0xE460, 0xEC40, 0xEC20, 0xEC00, 0xEBE0, 0xEBC0, 0xEBA0, 0xEB80, 0xEB60, 0xEB40,
  0xEB20, 0xEB00, 0xEAE0, 0xEAC0, 0xEAA0, 0xEA80, 0xEA60, 0xEA40, 0xF220, 0xF200,
  0xF1E0, 0xF1C0, 0xF1A0, 0xF180, 0xF160, 0xF140, 0xF100, 0xF0E0, 0xF0C0, 0xF0A0,
  0xF080, 0xF060, 0xF040, 0xF020, 0xF800
};

void smooth(float* pixels, float* output) {
    for (int y = 1; y < SIZE_Y - 1; y++) {
        for (int x = 1; x < SIZE_X - 1; x++) {
            int sum = 0;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    sum += pixels[(y + dy) * SIZE_X + (x + dx)];
                }
            }
            output[y * SIZE_X + x] = sum / 9; // average of 3x3
        }
    }

    // Optionally, copy borders unmodified or set to 0
    for (int x = 0; x < SIZE_X; x++) {
        output[0 * SIZE_X + x] = pixels[0 * SIZE_X + x];
        output[(SIZE_Y - 1) * SIZE_X + x] = pixels[(SIZE_Y - 1) * SIZE_X + x];
    }
    for (int y = 0; y < SIZE_Y; y++) {
        output[y * SIZE_X + 0] = pixels[y * SIZE_X + 0];
        output[y * SIZE_X + (SIZE_X - 1)] = pixels[y * SIZE_X + (SIZE_X - 1)];
    }
}

void smooth2x2(float* pixels, float* output) {
    for (int y = 0; y < SIZE_Y - 1; y++) {
        for (int x = 0; x < SIZE_X - 1; x++) {
            int sum =
                pixels[y * SIZE_X + x] +
                pixels[y * SIZE_X + (x + 1)] +
                pixels[(y + 1) * SIZE_X + x] +
                pixels[(y + 1) * SIZE_X + (x + 1)];

            output[y * SIZE_X + x] = sum / 4;
        }
    }

    // Copy the last row and column without smoothing (optional)
    for (int x = 0; x < SIZE_X; x++) {
        output[(SIZE_Y - 1) * SIZE_X + x] = pixels[(SIZE_Y - 1) * SIZE_X + x];
    }
    for (int y = 0; y < SIZE_Y; y++) {
        output[y * SIZE_X + (SIZE_X - 1)] = pixels[y * SIZE_X + (SIZE_X - 1)];
    }
}
void smooth3x3_float(const float* pixels, float* output) {
    for (int y = 1; y < SIZE_Y - 1; y++) {
        for (int x = 1; x < SIZE_X - 1; x++) {
            float sum =
                1 * pixels[(y - 1) * SIZE_X + (x - 1)] +
                2 * pixels[(y - 1) * SIZE_X + (x    )] +
                1 * pixels[(y - 1) * SIZE_X + (x + 1)] +

                2 * pixels[(y    ) * SIZE_X + (x - 1)] +
                4 * pixels[(y    ) * SIZE_X + (x    )] +
                2 * pixels[(y    ) * SIZE_X + (x + 1)] +

                1 * pixels[(y + 1) * SIZE_X + (x - 1)] +
                2 * pixels[(y + 1) * SIZE_X + (x    )] +
                1 * pixels[(y + 1) * SIZE_X + (x + 1)];

            output[y * SIZE_X + x] = sum / 16.0f;
        }
    }

    // Optional: copy borders directly (could also zero them or mirror)
    for (int x = 0; x < SIZE_X; x++) {
        output[0 * SIZE_X + x] = pixels[0 * SIZE_X + x];
        output[(SIZE_Y - 1) * SIZE_X + x] = pixels[(SIZE_Y - 1) * SIZE_X + x];
    }
    for (int y = 0; y < SIZE_Y; y++) {
        output[y * SIZE_X + 0] = pixels[y * SIZE_X + 0];
        output[y * SIZE_X + (SIZE_X - 1)] = pixels[y * SIZE_X + (SIZE_X - 1)];
    }
}

//networking init
void setUpNetworking(void * parameter) {
  
  //init ble
  if (!BLE.begin()) {
    delay(1000);
    Serial.println("failed to initialize BLE!");
  }
  sensorCharacteristic.addDescriptor(sensorCharacteristicDescriptor);
  sensorService.addCharacteristic(sensorCharacteristic);
  WifiCredentialsCharacteristic.addDescriptor(WifiCredentialsCharacteristicDescriptor);
  sensorService.addCharacteristic(WifiCredentialsCharacteristic);

  BLE.addService(sensorService);
  BLE.setDeviceName("June thermal 2");
  
  // Build scan response data packet
  BLEAdvertisingData scanData;
  scanData.setLocalName("June thermal 2");
  BLE.setAdvertisedService(sensorService); // Set the advertised service
  BLE.setScanResponseData(scanData);

  BLE.advertise();
  delay(1000);
  
  //report
  Serial.print(F("My address: "));
  Serial.println(BLE.address());
  Serial.print(F("Main service: "));
  Serial.println(sensorService.uuid());
  Serial.print(F("Main characteristic: "));
  Serial.println(sensorCharacteristic.uuid());

  //init wifi
  ssid = preferences.getString("ssid","");
  password = preferences.getString("password","");
  if (ssid && ssid.length()) {
    Serial.println(F("Using credentials: "));
    Serial.println(ssid);
    Serial.println(password);
    // attempt to connect to WiFi network:
    WiFi.begin(ssid, password);
    int i = 0;
    while (WiFi.status() != WL_CONNECTED) {
      Serial.println(F("Attempting to connect to WIFI:"));
      Serial.println(ssid);
      delay(500);
      i++;
      if (i > 10) {
        Serial.println(F("Wifi is not available, now live with it! Also consider using BLE to set it up!"));
        break;
      }
    }
    delay(100);
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("Wifi is up! ip: ");
      Serial.println(WiFi.localIP());
      showIpTimer = millis();
      server.listen(8888);
    } else {
      WiFi.mode(WIFI_OFF); // Disable Wi-Fi for power saving
    }
    wifi_status = WiFi.status();
  } else {
    Serial.println(F("Wifi is not available, now live with it! Also consider using BLE to set it up!"));
    WiFi.mode(WIFI_OFF); // Disable Wi-Fi for power saving
  }
  vTaskDelete(NULL);
}

// JPEG rendering callback
int jpegDrawCallback(JPEGDRAW *pDraw) {
  tft.pushImage(pDraw->x, pDraw->y, pDraw->iWidth, pDraw->iHeight, (uint16_t *)pDraw->pPixels);
  return 1;
}

uint32_t colorMap(float temp) {
  float lum;
  if (temp <= lowTemp) {
    lum = 0;
  } else if (temp >= highTemp) {
    lum = 1;
  } else {
    lum = (temp - lowTemp) / (highTemp - lowTemp);
  }
  int index = lum * ((sizeof(camColors) / sizeof(uint16_t)) - 1 );
  return camColors[index];
}

//just output formatter
void print_t(float t) {
  String unit = "C";
  if(use_imperial){
    t = (t * 1.8) + 32;
    unit = "F";
  }

  if (t < -100) {
    tft.print(t, 0);
    return;
  }
  if (t < -10) {
    tft.print(t, 0);
    tft.print(unit);
    return;
  }
  if (t < 0) {
    tft.print(t, 1);
    return;
  }
  if (t < 10) {
    tft.print(t, 1);
    tft.print(unit+" ");
    return;
  }
  if (t < 100) {
    tft.print(t, 1);
    return;
  }
  if(use_imperial && t >= 1100) {
    tft.print(">");
    tft.print(t, 0);
    return;
  }else if (t >= 600) {
    tft.print(">");
    tft.print(t, 0);
    return;
  }
  tft.print(t, 0);
  tft.print(unit);
  tft.print(" ");
}

void adjustLimits(float low, float high) {
  float k;
  float spread = highTemp - lowTemp;
  k = low < lowTemp ? kFast : spread > 10 ? kSlow : 0;
  lowTemp = lowTemp - k * (lowTemp - low);
  k = high > highTemp ? kFast : spread > 10 ? kSlow : 0;
  highTemp = highTemp - k * (highTemp - high);
}

//ble broadcast
void sendSensorData(float power) {
  DynamicJsonDocument doc(JSON_SIZE);
  String sensorStr;
  for(uint8_t batch = 0; batch<12; batch++){
    doc.clear();
    JsonArray sensor = doc.createNestedArray("sensor");
    for (int i = 0; i < 64; i++) {
      sensor.add((uint16_t)pixels[64*batch+i]);
    }
    doc["power"] = power;
    doc["batch"] = batch;
    serializeJson(doc, sensorStr);

    // Write the data buffer to sensorCharacteristic
    sensorCharacteristic.writeValue(sensorStr);
    Serial.println(sensorStr);
  }
}

/////////////SETUP AND LOOP/////////////////

void setup() {
  preferences.begin("settings", false);
  use_imperial  = preferences.getBool("use_imperial", false);
  currentFilter = preferences.getString("filter","none");
  button35.attachClick(switchMeasures);
  button0.attachClick(switchFilters);
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(1000000); // max 1 MHz
  mlx.begin(MLX90640_I2CADDR_DEFAULT, &Wire);
  mlx.setMode(MLX90640_CHESS);
  mlx.setResolution(MLX90640_ADC_18BIT);
  mlx.setRefreshRate(MLX90640_16_HZ);
  tft.init();
  tft.setSwapBytes(true);
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  xTaskCreate(setUpNetworking, "setUpNetworking", 4096, NULL, 1, NULL);
  Serial.println("Ready");
}


void loop() {

  button35.tick();
  button0.tick();

  mlx.getFrame(pixels);//can return 0

  float min = 999;
  float max = -999;
  
  for (uint8_t h=0; h<SIZE_X-4; h++) {//here we are skipping 2 border pixels cause of bug with dead pixel in the corner
    for (uint8_t w=0; w<SIZE_Y-4; w++) {
      float val = pixels[(h+2)*32 + w+2];
      if (val < min) min = val;
      if (val > max) max = val;
    }
  }

  if(max-min < 500) adjustLimits(min, max);//sometimes pixels report upper limit values for no reason, that fixes it
  
  //battery info
  float power = ((((float)analogRead(34) / 4095.0) * 7.26) - 3.2) * 100;//34 pin
  power = power / 60.0; // Normalizing to 1 (100%) at 60%
  power = power * 100; // Scale to show 100% at full charge

  power = pwr.filtered(power);

  if (mode != "stream") {
    
    float midpoint_temp = (pixels[399] + pixels[400] + pixels[431] + pixels[432]) / 4;
    
    if(currentFilter == "2x2")smooth(pixels,smoother_pixels);
    if(currentFilter == "3x3")smooth2x2(pixels,smoother_pixels);

    for (int y = 0; y < SIZE_Y; y++) {
      for (int x = 0; x < SIZE_X; x++) {
        float val;
        if(currentFilter != "none") val = smoother_pixels[y*SIZE_X + x];
        else val = pixels[y*SIZE_X + x];
        uint32_t color = colorMap(val);
        tft.fillRect(SIZE_X*PIXSIZE-x*PIXSIZE, y*PIXSIZE+7, PIXSIZE, PIXSIZE, color);//mirrored for some reason
      }
    }

    //aimer
    tft.fillRect(90, 66, 1, 1, 0xFFFF);

    //midpoint_temp
    tft.setTextSize(2);
    tft.setCursor(text_field_start, 47);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    print_t(midpoint_temp);

    //min and max
    tft.setCursor(text_field_start, 11 );
    tft.setTextColor(TFT_RED, TFT_BLACK);
    print_t(max);
    tft.setCursor(text_field_start, 83 );
    tft.setTextColor(0x66FF, TFT_BLACK);
    print_t(min);

    

    if(showIpTimer){
      if (millis() - showIpTimer <= 5000) {
        
        tft.setTextSize(1);
        tft.fillRect(text_field_start, 110, SCREENX, SCREENY, TFT_BLACK);
        tft.setCursor(text_field_start, 118);
        tft.setTextColor(TFT_GREEN, TFT_BLACK);
        
        String ip_address = WiFi.localIP().toString();

        // Split the IP address into parts
        int dot1 = ip_address.indexOf('.');
        int dot2 = ip_address.indexOf('.', dot1 + 1);
        int dot3 = ip_address.indexOf('.', dot2 + 1);

        // Print the first two numbers on one line at y=110
        tft.setCursor(text_field_start, 110);
        tft.print(ip_address.substring(0, dot2));

        // Print the last two numbers on the other line at y=120
        tft.setCursor(text_field_start, 120);
        tft.print(ip_address.substring(dot2 + 1));
        
      }else{
        tft.fillRect(text_field_start, 118, 120, 30, TFT_BLACK);
        showIpTimer = 0;
      }
    }else{
      tft.setTextSize(1);
      tft.setCursor(text_field_start, 110);
      tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
      tft.print("pwr ");
      if (power < 0)power = 0;
      if (power > 120) {
        tft.setTextColor(TFT_GREEN, TFT_BLACK);
        tft.print("ext ");
      } else {
        
        if (power > 100)power = 100;
        if (power <= 50 && power >= 10)tft.setTextColor(TFT_YELLOW, TFT_BLACK);
        if (power < 10)tft.setTextColor(TFT_PINK, TFT_BLACK);
        if (power < 100)tft.print(" ");
        if (power < 10)tft.print(" ");
        
        tft.print(power, 0);
        tft.print("%");
      }
  
      //network status
      if (wifi_status == WL_NO_SHIELD) {
        //do nth, wifi is off until restart
      } else if (wifi_status == WL_CONNECTED) {
        tft.setTextColor(TFT_GREEN, TFT_BLACK);
        tft.setCursor(text_field_start, 120);
        tft.print("wifi");
      } else {
        tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
        tft.setCursor(text_field_start, 120);
        tft.print("wifi");
      }
    }
  }

  // Listen for BLE connections
  BLEDevice central = BLE.central();
  if (central) {
    sendSensorData(power);
    if (!showIpTimer && mode != "stream") {
      tft.setTextSize(1);
      tft.setTextColor(TFT_GREEN, TFT_BLACK);
      tft.setCursor(text_field_start + 30, 120);
      tft.print("bt");
    }

    if (WifiCredentialsCharacteristic.written()) {
      String receivedValue = WifiCredentialsCharacteristic.value();
      wifi_credentials.clear();
      if (deserializeJson(wifi_credentials, receivedValue) == DeserializationError::Ok) {
          const char* ssid = wifi_credentials["ssid"];
          const char* password = wifi_credentials["password"];

          if (ssid && password) {
              preferences.putString("ssid", ssid);
              preferences.putString("password", password);
          } else {
              tft.println("Missing ssid or password in received JSON data.");
          }
      } else {
          tft.println("Error deserializing JSON data.");
      }
      Serial.println("Saved WiFi credentials: " + receivedValue);
      Serial.println(F("Restarting device"));
      sleep(1000);
      esp_restart();
    }
  } else {
    if (!showIpTimer && mode != "stream") {
      tft.setTextSize(1);
      tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
      tft.setCursor(text_field_start + 30, 120);
      tft.print("bt");
    }
  }

  //stream mode stuff
  if (wifi_status == WL_CONNECTED) {
    if (server.poll()) {
      client = server.accept();
    }
    modeCurrentTime = millis();
    if (client.available()) {
      client.poll();
      mode = "stream";

      WebsocketsMessage msg = client.readBlocking();
      jpeg.openRAM((uint8_t *)msg.c_str(), msg.length(), jpegDrawCallback);
      jpeg.decode(0, 0, 0);
      client.send("k");

      modeLastTime = modeCurrentTime;
    } else if (mode == "stream" && modeCurrentTime - modeLastTime >= 3000) {
      mode = "thermal";
      tft.fillScreen(TFT_BLACK);
    }
  }
}
