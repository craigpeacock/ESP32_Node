/*
 * ADXL345 - Analog Devices 3-axis accelerometer code
 * Copyright (C) 2021 Craig Peacock
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 */

#include <stdio.h>
#include <string.h>
#include "esp_event.h"
#include "i2c.h"
#include "esp_log.h"
#include "adxl345.h"
#include "driver/gpio.h"
#include <byteswap.h>

void adxl345_init(uint8_t i2c_master_port)
{
	printf("Manufacturer ID:        0x%02X\r\n",i2c_read_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_DEVID));
	i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_POWER_CTL, 0b00001000);	// Enable measure mode

	// Enable threshold interrupt on Z axis
	i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_THRESH_ACT, 4);			// Set threshold
	i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_ACT_INACT_CTL, ACT_AC_COUPLED | ACT_Z_EN);	// Enable activity in Z axis
	i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_INT_MAP, 0b00000000);		// All functions generate INT1
	i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_INT_ENABLE, ACTIVITY);		// Enable activity function
}

int16_t adxl345_read_x(uint8_t i2c_master_port)
{
	return (__bswap16(i2c_read_short(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_DATAX)));
}

int16_t adxl345_read_y(uint8_t i2c_master_port)
{
	return (__bswap16(i2c_read_short(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_DATAY)));
}

int16_t adxl345_read_z(uint8_t i2c_master_port)
{
	return (__bswap16(i2c_read_short(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_DATAZ)));
}

int16_t adxl345_read_axes(uint8_t i2c_master_port, adxl345_data_t *data)
{
	if (data == NULL) {
		return ESP_ERR_INVALID_ARG;
	}

	data->x = adxl345_read_x(i2c_master_port);
	data->y = adxl345_read_y(i2c_master_port);
	data->z = adxl345_read_z(i2c_master_port);

	if (data->x == 0 && data->y == 0 && data->z == 0) {
		return ESP_ERR_NOT_FOUND; // No data read
	}

	return ESP_OK;
}

 int16_t adxl345_read_axes_optimized(uint8_t i2c_master_port, adxl345_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    
    uint8_t raw_data[6];  // 6 bytes for X, Y, Z (2 bytes each)
    
    // Read all 6 bytes in one transaction starting from DATAX0
    esp_err_t ret = i2c_read_buf_optimized(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_DATAX, raw_data, 6);
    
    if (ret != ESP_OK) {
        return ret;
    }
    
    // Convert raw bytes to 16-bit signed values (little-endian)
    data->x = (int16_t)((raw_data[1] << 8) | raw_data[0]);
    data->y = (int16_t)((raw_data[3] << 8) | raw_data[2]);
    data->z = (int16_t)((raw_data[5] << 8) | raw_data[4]);
    
    return ESP_OK;
}

void adxl345_setup_activity_interrupt(uint8_t i2c_master_port, uint8_t threshold, uint8_t axes_mask)
{
    // Set activity threshold (scale: 62.5mg/LSB, so threshold*62.5mg)
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_THRESH_ACT, threshold);
    
    // Configure which axes to monitor and AC/DC coupling
    // axes_mask can be: ACT_X_EN | ACT_Y_EN | ACT_Z_EN
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_ACT_INACT_CTL, 
                   ACT_AC_COUPLED | axes_mask);
    
    // Map interrupt to INT1 pin (0) or INT2 pin (1)
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_INT_MAP, 0x00); // All to INT1
    
    // Enable activity interrupt
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_INT_ENABLE, ACTIVITY);
    
    printf("Activity interrupt configured: threshold=%d (%.1fg), axes=0x%02X\n", 
           threshold, threshold * 0.0625f, axes_mask);
}

void adxl345_setup_inactivity_interrupt(uint8_t i2c_master_port, uint8_t threshold, uint8_t time_seconds)
{
    // Set inactivity threshold
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_THRESH_INACT, threshold);
    
    // Set inactivity time (1 LSB = 1 second)
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_TIME_INACT, time_seconds);
    
    // Enable inactivity on all axes with AC coupling
    uint8_t current_control = i2c_read_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_ACT_INACT_CTL);
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_ACT_INACT_CTL, 
                   current_control | INACT_AC_COUPLED | INACT_X_EN | INACT_Y_EN | INACT_Z_EN);
    
    // Enable both activity and inactivity interrupts
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_INT_ENABLE, 
                   ACTIVITY | INACTIVITY);
}

void adxl345_power_down(uint8_t i2c_master_port)
{
    // Set the power control register to put the device in standby mode
    i2c_write_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_POWER_CTL, 0x00);
    printf("ADXL345 powered down.\n");
}



