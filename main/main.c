#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Same wiring as the robot firmware: MAX98357A on 7/15/16, INMP441 on 4/5/6.
#define RATE 16000
#define N 512

static int32_t buf[N];

static i2s_chan_handle_t open_channel(i2s_port_t port, bool tx, int bclk, int ws, int data) {
    i2s_chan_handle_t handle;
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(port, I2S_ROLE_MASTER);
    chan.auto_clear = true;
    ESP_ERROR_CHECK(i2s_new_channel(&chan, tx ? &handle : NULL, tx ? NULL : &handle));
    i2s_std_config_t cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = bclk,
            .ws = ws,
            .dout = tx ? data : I2S_GPIO_UNUSED,
            .din = tx ? I2S_GPIO_UNUSED : data,
        },
    };
    cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(handle, &cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(handle));
    return handle;
}

static void beep(i2s_chan_handle_t spk) {
    size_t done;
    int t = 0;
    for (int block = 0; block < RATE / N; ++block) {  // About one second of 800 Hz.
        for (int i = 0; i < N; ++i, ++t) {
            buf[i] = (int32_t)(sinf(2.0f * 3.14159265f * 800.0f * (t % 20) / RATE) * 400000000.0f);
        }
        i2s_channel_write(spk, buf, sizeof(buf), &done, portMAX_DELAY);
    }
}

static void listen(i2s_chan_handle_t mic) {
    size_t done;
    for (int second = 0; second < 5; ++second) {
        int32_t lo = INT32_MAX, hi = INT32_MIN;
        for (int block = 0; block < RATE / N; ++block) {
            if (i2s_channel_read(mic, buf, sizeof(buf), &done, pdMS_TO_TICKS(1000)) != ESP_OK) {
                continue;
            }
            for (int i = 0; i < (int)(done / sizeof(int32_t)); ++i) {
                int32_t v = buf[i] >> 14;
                if (v < lo) lo = v;
                if (v > hi) hi = v;
            }
        }
        int level = hi >= lo ? (int)(hi - lo) : 0;
        printf("MIC level: %6d  %s\n", level,
               level == 0 ? "SIGNAL JOQ" : "signal bar (soilesen osedi)");
    }
}

void app_main(void) {
    i2s_chan_handle_t spk = open_channel(I2S_NUM_0, true, 15, 16, 7);
    i2s_chan_handle_t mic = open_channel(I2S_NUM_1, false, 5, 4, 6);
    while (true) {
        printf("\n--- DINAMIK: 1 sekund dybys ---\n");
        beep(spk);
        vTaskDelay(pdMS_TO_TICKS(500));
        printf("--- MIKROFON: soileniz ---\n");
        listen(mic);
    }
}
