#pragma once

#include "i2c/I2cBus.h"
#include <esp_log.h>

class Esp32Board {
public:
    Esp32Board() noexcept(false) : i2cBus_(i2cConfig)
    {
        ESP_LOGI("Esp32Board", "I2C diagnostic on GPIO%d (SDA) and GPIO%d (SCL)",
                 i2cConfig.sda_io_num, i2cConfig.scl_io_num);
    }

    [[nodiscard]] const I2cBus& i2cBus() const
    {
        return i2cBus_;
    }

private:
    static constexpr i2c_master_bus_config_t i2cConfig{
        .i2c_port = I2C_NUM_0,
        .sda_io_num = GPIO_NUM_8,
        .scl_io_num = GPIO_NUM_9,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .intr_priority = 0,
        .trans_queue_depth = 0,
        .flags = {},
    };

    I2cBus i2cBus_;
};
