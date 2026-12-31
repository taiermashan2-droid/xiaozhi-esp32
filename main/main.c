#include <stdbool.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Join all six pins to one empty breadboard strip. Audio modules must be disconnected.
// Only one pin is ever an output, so the pins cannot fight each other.
#define COUNT 6
static const int PINS[COUNT] = {4, 5, 6, 7, 15, 16};
static const char *NAMES[COUNT] = {"mic WS", "mic SCK", "mic SD", "amp DIN", "amp BCLK", "amp LRC"};

static void all_inputs(void) {
    for (int i = 0; i < COUNT; ++i) {
        gpio_reset_pin(PINS[i]);
        gpio_set_direction(PINS[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(PINS[i], GPIO_FLOATING);
    }
}

static bool follows(int out, int in, int level) {
    all_inputs();
    // Pull the input the opposite way, so only a real connection can pass.
    gpio_set_pull_mode(in, level ? GPIO_PULLDOWN_ONLY : GPIO_PULLUP_ONLY);
    gpio_set_direction(out, out == in ? GPIO_MODE_INPUT_OUTPUT : GPIO_MODE_OUTPUT);
    gpio_set_level(out, level);
    vTaskDelay(pdMS_TO_TICKS(20));
    return gpio_get_level(in) == level;
}

static bool link_ok(int out, int in) {
    bool high = follows(out, in, 1);
    return follows(out, in, 0) && high;
}

void app_main(void) {
    while (true) {
        bool sends[COUNT] = {false}, receives[COUNT] = {false}, self[COUNT];
        for (int i = 0; i < COUNT; ++i) {
            self[i] = link_ok(PINS[i], PINS[i]);
            for (int j = 0; j < COUNT; ++j) {
                if (i != j && link_ok(PINS[i], PINS[j])) {
                    sends[i] = receives[j] = true;
                }
            }
        }
        all_inputs();
        printf("\n--- PIN TEST ---\n");
        for (int i = 0; i < COUNT; ++i) {
            bool ok = self[i] && sends[i] && receives[i];
            printf("GPIO %2d (%-8s): %s  [ozi:%s shygu:%s kiru:%s]\n", PINS[i], NAMES[i],
                   ok ? "OK  " : "QATE", self[i] ? "+" : "-", sends[i] ? "+" : "-",
                   receives[i] ? "+" : "-");
        }
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}
