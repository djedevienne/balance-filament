// Polices U8g2 avec accents, affichées par LovyanGFX.
#pragma once
#include <LovyanGFX.hpp>
extern "C" {
extern const uint8_t u8g2_font_helvR12_tf[], u8g2_font_helvR14_tf[], u8g2_font_helvB14_tf[], u8g2_font_helvB18_tf[],
    u8g2_font_helvB24_tf[], u8g2_font_logisoso58_tn[];
}
static const lgfx::U8g2font P12(u8g2_font_helvR12_tf), P14(u8g2_font_helvR14_tf), G14(u8g2_font_helvB14_tf),
    G18(u8g2_font_helvB18_tf), G24(u8g2_font_helvB24_tf), CHIFFRES(u8g2_font_logisoso58_tn);
