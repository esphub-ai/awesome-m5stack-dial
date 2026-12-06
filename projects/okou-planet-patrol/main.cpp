// SPDX-License-Identifier: MIT
#include <M5Unified.h>
#include "Display.h"
#include "Game.h"
#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "eh_agent.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
constexpr int screenSize = 240;
constexpr int64_t stepUs = 10000;
constexpr int64_t frameUs = 32000;
constexpr int countLimit = 10000;
constexpr float degreesPerEdge = 2.25f;
constexpr auto encoderA = GPIO_NUM_41;
constexpr auto encoderB = GPIO_NUM_40;

void addEncoderChannel(pcnt_unit_handle_t unit, gpio_num_t edge, gpio_num_t level,
                       pcnt_channel_edge_action_t rising, pcnt_channel_edge_action_t falling) {
    pcnt_chan_config_t config{};
    config.edge_gpio_num = edge;
    config.level_gpio_num = level;
    pcnt_channel_handle_t channel{};
    ESP_ERROR_CHECK(pcnt_new_channel(unit, &config, &channel));
    ESP_ERROR_CHECK(pcnt_channel_set_edge_action(channel, rising, falling));
    ESP_ERROR_CHECK(pcnt_channel_set_level_action(channel, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                                   PCNT_CHANNEL_LEVEL_ACTION_INVERSE));
}

pcnt_unit_handle_t startEncoder() {
    pcnt_unit_config_t config{};
    config.high_limit = countLimit;
    config.low_limit = -countLimit;
    config.flags.accum_count = 1;
    pcnt_unit_handle_t unit{};
    ESP_ERROR_CHECK(pcnt_new_unit(&config, &unit));
    pcnt_glitch_filter_config_t filter{};
    filter.max_glitch_ns = 1000;
    ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(unit, &filter));

    addEncoderChannel(unit, encoderA, encoderB, PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                      PCNT_CHANNEL_EDGE_ACTION_DECREASE);
    addEncoderChannel(unit, encoderB, encoderA, PCNT_CHANNEL_EDGE_ACTION_DECREASE,
                      PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    ESP_ERROR_CHECK(gpio_set_pull_mode(encoderA, GPIO_PULLUP_ONLY));
    ESP_ERROR_CHECK(gpio_set_pull_mode(encoderB, GPIO_PULLUP_ONLY));
    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(unit, countLimit));
    ESP_ERROR_CHECK(pcnt_unit_add_watch_point(unit, -countLimit));
    ESP_ERROR_CHECK(pcnt_unit_enable(unit));
    ESP_ERROR_CHECK(pcnt_unit_clear_count(unit));
    ESP_ERROR_CHECK(pcnt_unit_start(unit));
    return unit;
}
} // namespace

extern "C" void app_main() {
    auto config = M5.config();
    config.internal_spk = false;
    M5.begin(config);
    M5.Display.setBrightness(155);
    M5.BtnA.setDebounceThresh(14);

    const auto encoder = startEncoder();
    M5Canvas sprite(&M5.Display);
    sprite.setPsram(false);
    sprite.setColorDepth(16);
    if (sprite.createSprite(screenSize, screenSize) == nullptr) {
        sprite.setColorDepth(8);
        sprite.createSprite(screenSize, screenSize);
    }
    const bool buffered = sprite.width() == screenSize;
    lgfx::LGFXBase& display = buffered
        ? static_cast<lgfx::LGFXBase&>(sprite) : M5.Display;
    setGameDisplay(display);
    gameInit(esp_random());

    auto draw = [&] {
        display.startWrite();
        gameDraw();
        display.endWrite();
        if (buffered) sprite.pushSprite(0, 0);
    };
    draw();

    auto wifi = eh_agent_start();
    if (wifi == ESP_OK) wifi = eh_manage_wifi();
    if (wifi != ESP_OK) ESP_LOGW("planet-patrol", "EspHub setup: %s", esp_err_to_name(wifi));

    auto tickTime = esp_timer_get_time();
    auto frameTime = tickTime;
    int previousCount = 0;
    for (;;) {
        M5.update();
        int count = previousCount;
        if (pcnt_unit_get_count(encoder, &count) == ESP_OK && count != previousCount) {
            gameTurn(static_cast<float>(static_cast<int64_t>(count) - previousCount) * degreesPerEdge);
            previousCount = count;
        }

        const auto now = esp_timer_get_time();
        if (now - tickTime > 150000) tickTime = now - 150000;
        while (now - tickTime >= stepUs) {
            gameTick();
            tickTime += stepUs;
        }

        const bool fired = M5.BtnA.wasPressed();
        if (fired) gamePress();
        if (fired || now - frameTime >= frameUs) {
            draw();
            frameTime = now;
        }
        vTaskDelay(1);
    }
}
