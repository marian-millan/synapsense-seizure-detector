#include "led.h"
#include <nrf.h>

static const uint32_t ALL_LEDS = LED_RED_BIT | LED_GREEN_BIT | LED_BLUE_BIT;

void ledInit() {
  NRF_P0->DIRSET = ALL_LEDS;  // like DDRx |= ... : set pins as outputs
  NRF_P0->OUTSET = ALL_LEDS;  // active-low, so HIGH = off
}

void ledOn(uint32_t colorMask)  { NRF_P0->OUTCLR = colorMask; }
void ledOff(uint32_t colorMask) { NRF_P0->OUTSET = colorMask; }

void ledToggle(uint32_t colorMask) {
  NRF_P0->OUT ^= colorMask;  // like PORTC ^= (1 << 7)
}
