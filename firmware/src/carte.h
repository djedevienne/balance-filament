// Carte « 4.0inch ESP32-32E Display » (E32R40T et équivalentes) :
// écran ST7796 320 x 480 et tactile résistif XPT2046 sur le même bus SPI.
#pragma once
#include <LovyanGFX.hpp>

class Carte : public lgfx::LGFX_Device {
  lgfx::Bus_SPI bus_;
  lgfx::Panel_ST7796 dalle_;
  lgfx::Light_PWM lumiere_;
  lgfx::Touch_XPT2046 tactile_;

 public:
  Carte() {
    {
      auto c = bus_.config();
      c.spi_host = SPI2_HOST;
      c.freq_write = 40000000;
      c.freq_read = 16000000;
      c.pin_sclk = 14;
      c.pin_mosi = 13;
      c.pin_miso = 12;
      c.pin_dc = 2;
      bus_.config(c);
      dalle_.setBus(&bus_);
    }
    {
      auto c = dalle_.config();
      c.pin_cs = 15;
      c.pin_rst = -1;  // relié au bouton RESET de la carte
      c.panel_width = 320;
      c.panel_height = 480;
      c.invert = false;
      c.rgb_order = false;
      c.bus_shared = true;
      dalle_.config(c);
    }
    {
      auto c = lumiere_.config();
      c.pin_bl = 27;
      c.freq = 12000;
      c.pwm_channel = 7;
      lumiere_.config(c);
      dalle_.setLight(&lumiere_);
    }
    {
      auto c = tactile_.config();
      c.x_min = 200;
      c.x_max = 3900;
      c.y_min = 200;
      c.y_max = 3900;
      c.pin_int = 36;
      c.bus_shared = true;
      c.spi_host = SPI2_HOST;
      c.freq = 1000000;
      c.pin_sclk = 14;
      c.pin_mosi = 13;
      c.pin_miso = 12;
      c.pin_cs = 33;
      tactile_.config(c);
      dalle_.setTouch(&tactile_);
    }
    setPanel(&dalle_);
  }

  // Coupe l'ampli audio et la LED de la carte, inutilisés ici (actifs à l'état bas).
  static void couperInutile() {
    for (int p : {4, 16, 17, 22, 5}) {
      pinMode(p, OUTPUT);
      digitalWrite(p, HIGH);
    }
  }
};
