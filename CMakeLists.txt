cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sensor_node)

target_sources(app PRIVATE src/main.c)
target_sources_ifdef(CONFIG_REPORT_BLE app PRIVATE src/report_ble.c)
target_sources_ifdef(CONFIG_REPORT_UART app PRIVATE src/report_uart.c)
target_sources_ifdef(CONFIG_BME280_ONESHOT app PRIVATE
	drivers/bme280/bme280.c
	drivers/bme280/calib.c
)
