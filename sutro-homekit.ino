#include <Arduino.h>
#include "pin_config.h"
#include <esp32-hal-ledc.h>
#include "esp_wifi.h"

#include "HomeSpan.h"

// GPIO you wired to SIG
constexpr int MOS_PIN      = 22;

// --- PWM engine settings ---
constexpr int pwmChannel   = 0;     // 0‑15 on ESP32
constexpr int pwmFreq      = 5000;  // 5 kHz (quiet, below the board’s 20 kHz limit)
constexpr int pwmResolution= 10;    // 0‑1023 steps

char cstr[16];

void setBrightness(float level) {
  level = constrain(level, 0.0f, 1.0f);
  uint32_t duty = uint32_t(level * ((1 << pwmResolution) - 1));
  ledcWrite(MOS_PIN, duty);

  sprintf(cstr, "%3.0f", level * 100);
  Serial.println(cstr);
}

struct Sutro : Service::LightBulb {       // Dimmable LED
  SpanCharacteristic *power;                        // reference to the On Characteristic
  SpanCharacteristic *level;                        // NEW! Create a reference to the Brightness Characteristic instantiated below
  
  Sutro() : Service::LightBulb(){       // constructor() method

    power=new Characteristic::On();     
                
    level=new Characteristic::Brightness(50);       // NEW! Instantiate the Brightness Characteristic with an initial value of 50% (same as we did in Example 4)
    level->setRange(1,100,1);                       // NEW! This sets the range of the Brightness to be from a min of 5%, to a max of 100%, in steps of 1% (different from Example 4 values)

  } // end constructor

  boolean update(){                              // update() method
    int i = power->getNewVal()*level->getNewVal();
    setBrightness(i / 100.0f);
   
    return(true);                               // return true
  }
};

void setup(void) {
  WiFi.mode(WIFI_STA);
  esp_wifi_set_max_tx_power(40); 

  Serial.begin(115200);

  homeSpan.begin(Category::Lighting,"Sutro");

  new SpanAccessory();                              // Begin by creating a new Accessory using SpanAccessory(), no arguments needed
    new Service::AccessoryInformation();            // HAP requires every Accessory to implement an AccessoryInformation Service
      new Characteristic::Identify();   
      
  new Sutro();                       // Create the Light Bulb Service

  ledcAttach(MOS_PIN, pwmFreq, pwmResolution); 
}

void loop() {
  homeSpan.poll();
}
