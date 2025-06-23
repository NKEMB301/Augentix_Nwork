/*
 * sensor_comm.h: Functions for communicating with the sensor.
 *
 * Copyright (C) 2014- Augentix Inc.
 */

#ifndef UBOOT_SENSOR_COMM_H_
#define UBOOT_SENSOR_COMM_H_

#include <linux/types.h>

#include "sensor.h"

#define SENSOR_DELAY_REG (0xFFFF)

/* I2C */
/**
 * @brief Update sensor's registers through I2C
 *
 * @param slave_addr I2C slave address of the target sensor.
 * @param cmd { register, value } pairs of the commands.
 * @param num_of_write Length of the commands.
 * @param addr_len Length of the register address.
 * @param data_len Length of the register data.
 * @return Number of commands successfully written.
 */
int i2c_write_seq(int slave_addr, const SensCmd *cmd, int num_of_write, int addr_len, int data_len);

/* GPIO */
/**
 * @brief Set GPIO's direction to output.
 *
 * @param gpio_id Id of the GPIO.
 * @param pin_cfg Additional GPIO configuration value.
 */
void set_gpio_out(int gpio_id, uint32_t pin_cfg);
/**
 * @brief Set GPIO's output level.
 *
 * @param gpio_id Id of the GPIO
 * @param level GPIO's output level. 0: low, 1: high.
 */
void set_gpio_value(int gpio_id, int level);

#endif // UBOOT_SENSOR_COMM_H_
