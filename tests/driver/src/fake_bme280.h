#ifndef FAKE_BME280_H
#define FAKE_BME280_H

#include <stdbool.h>
#include <stdint.h>

void fake_set_raw(uint32_t temp, uint32_t press, uint16_t hum);
void fake_set_stuck(bool on);
void fake_set_offline(bool on);
int fake_conversions(void);

#endif
