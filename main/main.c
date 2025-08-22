/*
 * ESP32 Node example code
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

#include "freertos/FreeRTOS.h"

#include "esp_log.h"
#include "esp_system.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "i2c.h"
#include "adxl345.h"
#include "Pm.h"

static const char *TAG = "MAIN";
adxl345_data_t data;

// TaskHandle_t adxl345_task_handle = NULL;

#define ADXL345_INT_PIN 17 // Choose your interrupt pin
bool interupt_flag = false;

// Interrupt handler
static void IRAM_ATTR adxl345_interrupt_handler(void *arg)
{
	interupt_flag = true;
}

void setup_gpio_interrupt(void)
{
	gpio_config_t io_conf = {
		.pin_bit_mask = (1ULL << ADXL345_INT_PIN),
		.mode = GPIO_MODE_INPUT,
		.pull_up_en = GPIO_PULLUP_ENABLE,
		.pull_down_en = GPIO_PULLDOWN_DISABLE,
		.intr_type = GPIO_INTR_POSEDGE // as per dibin's schematic the pins are PO edge
	};

	gpio_config(&io_conf);
	gpio_install_isr_service(0);
	gpio_isr_handler_add(ADXL345_INT_PIN, adxl345_interrupt_handler, NULL);
}

void adxl345_handle_interrupt(uint8_t i2c_master_port)
{
	uint8_t int_source = i2c_read_byte(i2c_master_port, ADXL345_SLAVE_ADDRESS, ADXL345_INT_SOURCE);

	printf("Interrupt Source: 0x%02X\n", int_source);

	if (int_source & ACTIVITY)
	{
		printf("Activity detected!\n");
	}

	if (int_source & INACTIVITY)
	{
		printf("Inactivity detected!\n");
	}

	if (int_source & DATA_READY)
	{
		printf("New data ready!\n");
	}

}

void app_main(void)
{
	i2c_init(I2C_CONTROLLER_1, 16, 7);

	// Initialize ADXL345
	adxl345_init(I2C_CONTROLLER_1);

	adxl345_setup_activity_interrupt(I2C_CONTROLLER_1, 8, ACT_X_EN);

	// Optional: Setup inactivity interrupt (threshold = 4, time = 5 seconds)
	// adxl345_setup_inactivity_interrupt(I2C_CONTROLLER_1, 4, 5);

	setup_gpio_interrupt();
	// adxl345_power_down(I2C_CONTROLLER_1); 

	while (1)
	{

	//	init_adc();
	//	BatteryPercentage();

		vTaskDelay(pdMS_TO_TICKS(1000));

		if (interupt_flag)
		{
			adxl345_handle_interrupt(I2C_CONTROLLER_1);

			adxl345_data_t data;

			if (adxl345_read_axes_optimized(I2C_CONTROLLER_1, &data) == ESP_OK)
			{
				printf("Current values - X: %d, Y: %d, Z: %d\n", data.x, data.y, data.z);
			}
		}
	}
}
