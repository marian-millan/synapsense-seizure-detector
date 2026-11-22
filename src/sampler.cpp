#include <Arduino.h>
#include <nrf.h>
#include "sampler.h"

// Shared between the interrupt and the main loop, so it must be volatile:
// otherwise the compiler may keep a stale copy in a register.
static volatile uint32_t pendingTicks = 0;

static ImuSample window[WINDOW_LEN];   // ring buffer
static uint32_t  head   = 0;           // where the next sample goes
static uint32_t  count  = 0;           // how many slots are filled
static uint32_t  missed = 0;

// ---------------------------------------------------------------------------
// Interrupt service routine: runs every 20 ms. Keep it short.

static void timer4Isr() {
  if (NRF_TIMER4->EVENTS_COMPARE[0]) {
    NRF_TIMER4->EVENTS_COMPARE[0] = 0;   // clear the flag (like TIFR on the AVR)
    (void)NRF_TIMER4->EVENTS_COMPARE[0]; // read back so the clear lands before we return
    pendingTicks++;
  }
}

void samplerInit() {
  NRF_TIMER4->TASKS_STOP  = 1;
  NRF_TIMER4->TASKS_CLEAR = 1;

  NRF_TIMER4->MODE      = TIMER_MODE_MODE_Timer;
  NRF_TIMER4->BITMODE   = TIMER_BITMODE_BITMODE_32Bit;
  NRF_TIMER4->PRESCALER = 4;                                // 16 MHz / 2^4 = 1 MHz, 1 tick = 1 us
  NRF_TIMER4->CC[0]     = 1000000 / SAMPLE_RATE_HZ;         // 20000 ticks = 20 ms
  NRF_TIMER4->SHORTS    = TIMER_SHORTS_COMPARE0_CLEAR_Msk;  // restart at 0 on match (CTC mode)
  NRF_TIMER4->INTENSET  = TIMER_INTENSET_COMPARE0_Msk;      // interrupt on match (like TIMSK)

  NVIC_SetVector(TIMER4_IRQn, (uint32_t)&timer4Isr);  // point the vector table at our ISR
  NVIC_SetPriority(TIMER4_IRQn, 6);                   // below the Bluetooth stack
  NVIC_ClearPendingIRQ(TIMER4_IRQn);
  NVIC_EnableIRQ(TIMER4_IRQn);

  NRF_TIMER4->TASKS_START = 1;
}

bool samplerUpdate() {
  // Read and reset the counter with interrupts off, so a tick can't sneak in
  // between the two steps (the slides' cli() / sei()).
  noInterrupts();
  uint32_t ticks = pendingTicks;
  pendingTicks = 0;
  interrupts();

  if (ticks == 0) return false;
  if (ticks > 1) missed += ticks - 1;   // loop was busy for more than one period

  imuRead(window[head]);
  head = (head + 1) % WINDOW_LEN;
  if (count < WINDOW_LEN) count++;
  return true;
}

const ImuSample &samplerLatest() {
  return window[(head + WINDOW_LEN - 1) % WINDOW_LEN];
}

uint32_t samplerCount()  { return count; }
uint32_t samplerMissed() { return missed; }

uint32_t samplerWindow(ImuSample *out, uint32_t n) {
  if (n > count) n = count;
  uint32_t start = (head + WINDOW_LEN - n) % WINDOW_LEN;   // oldest of the n
  for (uint32_t i = 0; i < n; i++) {
    out[i] = window[(start + i) % WINDOW_LEN];
  }
  return n;
}
