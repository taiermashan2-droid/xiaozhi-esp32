#include <stdbool.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Jumper the pairs 4-5, 6-7 and 15-16. Audio modules must be disconnected.
static const int PAIRS[3][2] = {{4, 5}, {6, 7}, {15, 16}};

static bool follows(int out, int in, int level) {
    // Pull the input the opposite way, so only a real connection can pass.
    gpio_set_pull_mode(in, level ? GPIO_PULLDOWN_ONLY : GPIO_PULLUP_ONLY);
    gpio_set_level(out, level);
    vTaskDelay(pdMS_TO_TICKS(20));
    return gpio_get_level(in) == level;
}

static void test(int out, int in) {
    gpio_reset_pin(out);
    gpio_reset_pin(in);
    gpio_set_direction(in, GPIO_MODE_INPUT);
    gpio_set_direction(out, GPIO_MODE_OUTPUT);
    bool ok = follows(out, in, 1);
    ok = follows(out, in, 0) && ok;
    printf("GPIO %2d -> %2d : %s\n", out, in, ok ? "OK" : "QATE");
    gpio_reset_pin(out);
}

void app_main(void) {
    while (true) {
        printf("\n--- PIN TEST (4-5, 6-7, 15-16) ---\n");
        for (int i = 0; i < 3; ++i) {
            test(PAIRS[i][0], PAIRS[i][1]);
            test(PAIRS[i][1], PAIRS[i][0]);
        }
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}
