
// #include <stdio.h>
// #include <stdlib.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "driver/gpio.h"
// #include "driver/adc.h"
// #include "esp_adc_cal.h"

// /*********************************************************MACROS************************************************************* */
// #define DEFAULT_VREF    1100        //Use adc2_vref_to_gpio() to obtain a better estimate
// #define NO_OF_SAMPLES   564          //Multisampling
// /********************************************************TYPEDEF************************************************************ */

// /**************************************PRIVATE VARIABLES*****************************************/
// static esp_adc_cal_characteristics_t *adc_chars;

// static const adc_channel_t channel = ADC_CHANNEL_3;     // GPIO7 if ADC1, GPIO17 if ADC2
// static const adc_bits_width_t width = ADC_WIDTH_BIT_12;

// static const adc_atten_t atten = ADC_ATTEN_DB_0;
// static const adc_unit_t unit = ADC_UNIT_1;

// /*************************************************STATIC VARIABLES**************************************************** */

// /************************************************FUNCTION PROTOTYPE******************************************** */

// /************************************************FUNCTION DEFINITION******************************************************** */
// static void check_efuse(void)
// {

//     if (esp_adc_cal_check_efuse(ESP_ADC_CAL_VAL_EFUSE_TP) == ESP_OK) {
//         printf("eFuse Two Point: Supported\n");
//     } else {
//         printf("Cannot retrieve eFuse Two Point calibration values. Default calibration values will be used.\n");
//     }

// }


// static void print_char_val_type(esp_adc_cal_value_t val_type)
// {
//     if (val_type == ESP_ADC_CAL_VAL_EFUSE_TP) {
//         printf("Characterized using Two Point Value\n");
//     } else if (val_type == ESP_ADC_CAL_VAL_EFUSE_VREF) {
//         printf("Characterized using eFuse Vref\n");
//     } else {
//         printf("Characterized using Default Vref\n");
//     }
// }
// void BatteryPercentage()
// {
//     uint32_t percentage = 0;
//     uint32_t adc_read = 0;
    
//     // int32_t adc_reading = adc1_get(ADC1_CHANNEL_3);
//     // Convert ADC reading to voltage
//     float voltage = (adc_reading / 4095.0) * 3300; // 12-bit resolution
//     // Calculate battery percentage

//     if(voltage < 1500)
//     {
//         percentage = 0;
//     }
//     else if (voltage > 2100)
//     {
//         percentage = 100.0;
//     }
//     else
//     {        
//         for (int i = 0; i < NO_OF_SAMPLES; i++) 
//         {
//             adc_read += adc1_get_raw(ADC1_CHANNEL_3);
//         }

//         adc_read /= NO_OF_SAMPLES;
//         voltage = (adc_read / 4095.0) * 3300;
//         percentage = ((voltage - 1500) / (2100 - 1500)) * 100;
//     }
//     // printf("Battery Percentage: %d\n\r", percentage);
// }

// void init_adc()
// {
//      check_efuse();

//     //Configure ADC
//     if (unit == ADC_UNIT_1) {
//         adc1_config_width(width);
//         adc1_config_channel_atten(channel, atten);
//     } else {
//         adc2_config_channel_atten((adc2_channel_t)channel, atten);
//     }

//     //Characterize ADC
//     adc_chars = calloc(1, sizeof(esp_adc_cal_characteristics_t));
//     esp_adc_cal_value_t val_type = esp_adc_cal_characterize(unit, atten, width, DEFAULT_VREF, adc_chars);
//     print_char_val_type(val_type);
// }

