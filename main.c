#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "BME280_Driver.h"
#include "hardware/gpio.h"

#define I2C_PORT i2c0
#define I2C_SDA_PIN 4
#define I2C_SCL_PIN 5

int main() {
    stdio_init_all();
    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }
    sleep_ms(200); // Short settle delay once connected
    printf("USB Connected! Initializing I2C...\n");

    // 1. Initialize Pico I2C hardware at 100 kHz
    i2c_init(I2C_PORT, 100 * 1000);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);

    // 2. Initialize BME280 driver (try 0x77 if 0x76 fails)
    bme280_t sensor;
    int status = bme280_init(&sensor, I2C_PORT, 0x77);
    if (status != 0) {
        printf("BME280 init failed! Error code: %d\n", status);
        while (1) tight_loop_contents();
    }
    printf("BME280 initialized successfully!\n");

    // 3. Read and print measurements every second
    bme280_readings_t data;
    while (1) {
        if (bme280_read_all(&sensor, &data) == 0) {
            printf("Temp: %.2f C - %.2f F| Pressure: %.2f hPa | Humidity: %.2f %%\n",
                   data.temperature,
                   (data.temperature * 1.8f) +32.0f, // Convert Celsius to Fahrenheit
                   data.pressure / 100.0f, // Convert Pa to hPa
                   data.humidity);
        } else {
            printf("Failed to read sensor data.\n");
        }
        sleep_ms(1000);
    }
}