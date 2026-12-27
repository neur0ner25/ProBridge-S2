#include "NeoPico.h"
#include <cassert>
#include <cstdio>
static unsigned writes;
static uint32_t lastPixel;
unsigned pio_add_program(PIO, const void*) { return 0; }
void pio_sm_put_blocking(PIO, unsigned, uint32_t value) { ++writes; lastPixel = value; }
void ws2812_program_init(PIO, unsigned, unsigned, int, int, bool) {}
int main() {
    NeoPico led;
    led.Setup(16, 1, LED_FORMAT_GRB, pio1, 0);
    uint32_t color = 5u << 8; // exactly one stack object, protected by ASan
    led.SetFrame(&color); led.Show();
    assert(writes == 1 && lastPixel == color << 8);
    led.ChangeNumPixels(-1); led.SetFrame(&color); led.Show(); assert(writes == 1);
    led.ChangeNumPixels(100); led.SetFrame(&color); led.Show(); assert(writes == 2);
    led.Off(); assert(writes == 3 && lastPixel == 0);
    led.SetFrame(nullptr);
    puts("PASS: NeoPico one-pixel stack source and pixel-count bounds under ASan");
}
