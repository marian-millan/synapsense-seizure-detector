#pragma once
#include <stdint.h>

// Onboard RGB LED, driven directly through the nRF52840 GPIO registers
// (same idea as DDRC / PORTC from the AVR GPIO lab).
// XIAO nRF52840 pins: red P0.26, green P0.30, blue P0.06. Active-low.

enum LedColor : uint32_t {
  LED_RED_BIT   = (1UL << 26),
  LED_GREEN_BIT = (1UL << 30),
  LED_BLUE_BIT  = (1UL << 6),
};

void ledInit();
void ledOn(uint32_t colorMask);
void ledOff(uint32_t colorMask);
void ledToggle(uint32_t colorMask);
