#include "driver/rtc_io.h"
#include "esp_sleep.h"
#include "esp_log.h"

static void hold_low(gpio_num_t pin) {
    ESP_ERROR_CHECK(rtc_gpio_init(pin));
    ESP_ERROR_CHECK(rtc_gpio_pullup_dis(pin));
    ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(pin));
    ESP_ERROR_CHECK(rtc_gpio_set_level(pin, 0));
    ESP_ERROR_CHECK(rtc_gpio_set_direction(pin, RTC_GPIO_MODE_OUTPUT_ONLY));
    ESP_ERROR_CHECK(rtc_gpio_hold_en(pin));
}

void app_main(void) {
    // Mute the PCM5100A and park this side of the I2S switch. No radio,
    // timers or wake pins: only reset or a power cycle restarts this chip.
    hold_low(GPIO_NUM_32);
    hold_low(GPIO_NUM_25);
    hold_low(GPIO_NUM_26);
    hold_low(GPIO_NUM_27);
    ESP_ERROR_CHECK(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL));
    ESP_LOGI("standby", "Audio muted; ESP32 entering deep sleep without wake sources");
    esp_deep_sleep_start();
}
