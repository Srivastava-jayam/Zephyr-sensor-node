cmake_minimum_required(VERSION 3.20.0)

list(APPEND DTS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(driver_test)

target_sources(app PRIVATE
	src/main.c
	src/fake_bme280.c
	../../drivers/bme280/bme280.c
	../../drivers/bme280/calib.c
)
