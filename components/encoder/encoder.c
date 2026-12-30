/*
 * SPDX-FileCopyrightText: 2021-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "esp_check.h"
#include <encoder.h>

static const char *TAG = "encoder";

static uint32_t t0l_ticks = 0;
static uint32_t t0h_ticks = 0;
static uint32_t t1l_ticks = 0;
static uint32_t t1h_ticks = 0;

typedef struct {
    rmt_encoder_t base;
    rmt_encoder_t *bytes_encoder;
} rmt_led_strip_encoder_t;

static inline size_t encoder_encode(rmt_encoder_t *encoder, rmt_channel_handle_t channel, const void *primary_data, size_t data_size, rmt_encode_state_t *ret_state)
{
    rmt_led_strip_encoder_t *led_encoder = __containerof(encoder, rmt_led_strip_encoder_t, base);
    rmt_encoder_handle_t bytes_encoder = led_encoder->bytes_encoder;
    rmt_encode_state_t session_state = RMT_ENCODING_RESET;
    rmt_encode_state_t state = RMT_ENCODING_RESET;
    size_t encoded_symbols = 0;

    encoded_symbols += bytes_encoder->encode(bytes_encoder, channel, primary_data, data_size, &session_state);
    if (session_state & RMT_ENCODING_COMPLETE) {
        state |= RMT_ENCODING_COMPLETE;
    }
    if (session_state & RMT_ENCODING_MEM_FULL) {
        state |= RMT_ENCODING_MEM_FULL;
    }

    *ret_state = state;
    return encoded_symbols;
}

static inline esp_err_t encoder_delete(rmt_encoder_t *encoder)
{
    rmt_led_strip_encoder_t *led_encoder = __containerof(encoder, rmt_led_strip_encoder_t, base);
    rmt_del_encoder(led_encoder->bytes_encoder);
    free(led_encoder);
    return ESP_OK;
}

static inline esp_err_t encoder_reset(rmt_encoder_t *encoder)
{
    rmt_led_strip_encoder_t *led_encoder = __containerof(encoder, rmt_led_strip_encoder_t, base);
    rmt_encoder_reset(led_encoder->bytes_encoder);
    return ESP_OK;
}

esp_err_t encoder_start(const encoder_config_t *config, rmt_encoder_handle_t *ret_encoder)
{
    esp_err_t ret = ESP_OK;
    rmt_led_strip_encoder_t *led_encoder = NULL;
    ESP_GOTO_ON_FALSE(config && ret_encoder, ESP_ERR_INVALID_ARG, err, TAG, "invalid argument");

    led_encoder = calloc(1, sizeof(rmt_led_strip_encoder_t));
    ESP_GOTO_ON_FALSE(led_encoder, ESP_ERR_NO_MEM, err, TAG, "no mem for led strip encoder");

    led_encoder->base.encode = encoder_encode;
    led_encoder->base.del = encoder_delete;
    led_encoder->base.reset = encoder_reset;

    float ratio = (float)config->resolution / 1000000;
    t0l_ticks = (uint32_t)(ratio * 0.3);    // T0H=0.3us
    t0h_ticks = (uint32_t)(ratio * 0.9);    // T0L=0.9us
    t1l_ticks = (uint32_t)(ratio * 0.9);    // T0L=0.9us
    t1h_ticks = (uint32_t)(ratio * 0.3);    // T0H=0.3us
    
    // different led strip might have its own timing requirements, following parameter is for WS2812
    rmt_bytes_encoder_config_t bytes_encoder_config = {
        .bit0 = {
            .level0 = 1,
            .duration0 = t0l_ticks, // T0H=0.3us
            .level1 = 0,
            .duration1 = t0h_ticks, // T0L=0.9us
        },
        .bit1 = {
            .level0 = 1,
            .duration0 = t1l_ticks, // T1H=0.9us
            .level1 = 0,
            .duration1 = t1h_ticks, // T1L=0.3us
        },
        .flags.msb_first = 1 // WS2812 transfer bit order: G7...G0R7...R0B7...B0
    };
    ESP_GOTO_ON_ERROR(rmt_new_bytes_encoder(&bytes_encoder_config, &led_encoder->bytes_encoder), err, TAG, "create bytes encoder failed");

    *ret_encoder = &led_encoder->base;
    return ESP_OK;
err:
    if (led_encoder) {
        if (led_encoder->bytes_encoder) {
            rmt_del_encoder(led_encoder->bytes_encoder);
        }
        free(led_encoder);
    }
    return ret;
}