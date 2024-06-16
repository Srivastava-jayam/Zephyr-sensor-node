# zephyr-sensor-node

A small weather sensor built with Zephyr 3.6. It wakes up, reads temperature,
humidity and pressure from a BME280, reports them and goes back to sleep.

The same application builds for two boards:

- nRF52840 DK, reports over Bluetooth LE
- Nucleo-F446RE, reports over UART at 115200 baud

## Wiring

| BME280 | nRF52840 DK | Nucleo-F446RE |
| --- | --- | --- |
| VCC | VDD | 3V3 |
| GND | GND | GND |
| SDA | P0.26 | PB9 |
| SCL | P0.27 | PB8 |

The I2C address is `0x76`. For `0x77`, change the overlay in `boards/`.

## Setup

You need the Zephyr SDK 0.16.5, CMake 3.x and west. Clone this repo into an
empty folder with no spaces in its path, then from that folder:

```
west init -l zephyr-sensor-node
west update
west zephyr-export
pip install -r zephyr/scripts/requirements.txt
cd zephyr-sensor-node
```

## Build

For the nRF52840 DK:

```
west build -p -b nrf52840dk_nrf52840
west flash
```

For the Nucleo:

```
west build -p -b nucleo_f446re
west flash
```

Low power build for the nRF52840:

```
west build -p -b nrf52840dk_nrf52840 -- -DEXTRA_CONF_FILE=lowpower.conf
```

## Tests

The tests run in QEMU:

```
west build -p -b qemu_cortex_m3 tests/calib -t run
west build -p -b qemu_cortex_m3 tests/driver -t run
```

## Author

Jayam Srivastava
