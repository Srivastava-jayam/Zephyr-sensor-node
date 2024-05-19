cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(calib_test)

target_include_directories(app PRIVATE ../../drivers/bme280)
target_sources(app PRIVATE
	src/main.c
	../../drivers/bme280/calib.c
)
