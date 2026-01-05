#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/uart.h>
#include "rpmesg.h"
LOG_MODULE_REGISTER(app_main, LOG_LEVEL_INF);
#define printk(...) printk_override(__VA_ARGS__)
#define printf(...) printk_override(__VA_ARGS__)
static const struct device *uart1;
void uart1_init(void)
{
    uart1 = DEVICE_DT_GET(DT_NODELABEL(uart1));
    if (!device_is_ready(uart1)) {
        printk("UART1 not ready!\n");
    } else {
        printk("UART1 ready\n");
    }
}
int main(void)
{
    LOG_INF("Starting main app with RPMsg");
    /* Start RPMsg infrastructure */
    rpmsg_system_init();
    rpmsg_start_threads();
    printk("Hello from Zephyr main app!\n");
    send_message_to_linux("RPMsg up and running");
    /* Initialize UART1 */
    uart1_init();
    uint8_t c;
    while (1) {

        /* STEP 1 — POLL RX FROM UART1 (PuTTY input) */
        if (uart_poll_in(uart1, &c) == 0) {
            uart_poll_out(uart1, c+1);  // echo received char
        }

        k_msleep(10);
    }
    return 0;
}

