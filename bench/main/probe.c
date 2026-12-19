// Isolated two-node bench only. One single-shot frame per console command.
#include <stdio.h>
#include "driver/twai.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_5, GPIO_NUM_4, TWAI_MODE_NORMAL);
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    g.alerts_enabled = TWAI_ALERT_TX_SUCCESS | TWAI_ALERT_TX_FAILED | TWAI_ALERT_BUS_OFF;
    g.tx_queue_len = 0;
    puts("Isolated bench only. Press a for one ACK probe, r for one no-ACK receive check.");
    while (1) {
        int c = getchar();
        if (c != 'a' && c != 'r') {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
        g.mode = (c == 'a') ? TWAI_MODE_NORMAL : TWAI_MODE_NO_ACK;
        ESP_ERROR_CHECK(twai_driver_install(&g, &t, &f));
        ESP_ERROR_CHECK(twai_start());
        twai_message_t frame = {.identifier = 0x123, .data_length_code = 2,
            .data = {0xa5, 0x5a}, .flags = TWAI_MSG_FLAG_SS};
        ESP_ERROR_CHECK(twai_transmit(&frame, pdMS_TO_TICKS(100)));
        uint32_t alerts = 0;
        esp_err_t e = twai_read_alerts(&alerts, pdMS_TO_TICKS(500));
        if (e != ESP_OK || alerts & TWAI_ALERT_BUS_OFF)
            puts("INCONCLUSIVE: timeout or bus off");
        else if (alerts == TWAI_ALERT_TX_SUCCESS)
            puts(c=='a' ? "ACK observed" : "Check CANable for t1232A55A");
        else
            puts("TX failed: consistent with missing ACK or wiring error");
        twai_status_info_t info;
        ESP_ERROR_CHECK(twai_get_status_info(&info));
        if (info.state == TWAI_STATE_RUNNING) ESP_ERROR_CHECK(twai_stop());
        ESP_ERROR_CHECK(twai_driver_uninstall());
    }
}
