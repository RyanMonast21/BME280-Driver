#ifndef BME280_Driver_H //Include Guard to prevent multiple inclusions of the header file
#define BME280_Driver_H 

#include <stdint.h>         //Standard Libary
#include "hardware/i2c.h"   //I2C ReadWrite Libary for the Raspberry Pi Pico

//Device Address
#define BME280_ADDR_PRIM     0x76    //BME280 Datasheet page 32
#define BME280_ADDR_SEC      0x77    //BME280 Datasheet page 32, allows user a choice of which i2c address

//Register Addresses
#define REG_CHIP_ID     0xD0    //Datasheet 5.4.1 - Chip Identification Number
#define REG_RESET       0xE0    //Datasheet 5.4.2 - Reset
#define REG_CTRL_HUM    0xF2    //Datasheet 5.4.3 - Enable Humidity Reading
#define REG_STATUS      0xF3    //Datasheet 5.4.4 - Status Bit Reading
#define REG_CTRL_MEAS   0xF4    //Datasheet 5.4.5 - Enable Pressure and Temperature Readings
#define REG_CONFIG      0xF5    //Datasheet 5.4.6 - Config ReadWrite Register
#define REG_DATA_START  0xF7    //Datasheet 5.4.7 - First register for beginning reading operations

//Struct to hold the calibration data read from the BME280 sensor. This struct is used to hold the calibration coefficients that are necessary for accurate temperature, pressure, and humidity measurements.
typedef struct {    //Datasheet 4.2.2
    //Temperature - uint16_t is used for dig_T1 because it is an unsigned 16-bit integer, while int16_t is used for dig_T2 and dig_T3 because they are signed 16-bit integers.
    uint16_t dig_T1;
    int16_t dig_T2;
    int16_t dig_T3;
    
    //Pressure - uint16_t is used for dig_P1 because it is an unsigned 16-bit integer, while int16_t is used for dig_P2 through dig_P9 because they are signed 16-bit integers.
    uint16_t dig_P1;
    int16_t dig_P2;
    int16_t dig_P3;
    int16_t dig_P4;
    int16_t dig_P5;
    int16_t dig_P6;
    int16_t dig_P7;
    int16_t dig_P8;
    int16_t dig_P9;

    //Humidity - uint8_t is used for dig_H1 and dig_H3 because they are unsigned 8-bit integers, while int16_t is used for dig_H2, dig_H4, and dig_H5 because they are signed 16-bit integers. The dig_H6 is an int8_t because it is a signed 8-bit integer.
    uint8_t dig_H1;
    int16_t dig_H2;
    uint8_t dig_H3;
    int16_t dig_H4;
    int16_t dig_H5;
    int8_t dig_H6;

    int32_t  t_fine; //Used for temperature compensation calculations
} bme280_calib_t; //Performed to store the calibration data read from the BME280 sensor. This struct is used to hold the calibration coefficients that are necessary for accurate temperature, pressure, and humidity measurements.

//Struct to hold the BME280 sensor instance, including the I2C instance, the sensor's I2C address, and the calibration data.
typedef struct {
    i2c_inst_t *i2c;        //I2C Instance for later calling        
    // "*" is used as a pointer to since the pico has i2c built into the silicon and can be called directly from the pico sdk. The i2c instance is used to specify which I2C peripheral to use for communication with the BME280 sensor.
    uint8_t addr;           //I2C Address for targeting the BME280 sensor
    bme280_calib_t cal;     //Calibration Data for later calculations. The calibration data is read from the BME280 sensor during initialization and stored in this struct for later use in temperature, pressure, and humidity compensation calculations.
} bme280_t; //Struct to hold the BME280 sensor instance, including the I2C instance, the sensor's I2C address, and the calibration data.

//Output readings struct to hold the compensated temperature, pressure, and humidity readings from the BME280 sensor.
typedef struct {
    float temperature;  //Compensated Temperature Reading in degrees Celsius
    float pressure;     //Compensated Pressure Reading in Pascals
    float humidity;     //Compensated Humidity Reading in percentage
} bme280_readings_t; //Struct to hold the compensated temperature, pressure, and humidity readings from the BME280 sensor.

//Function Prototypes
int bme280_init(bme280_t *dev, i2c_inst_t *i2c_port, uint8_t i2c_addr); 
//Function to initialize the BME280 sensor. It takes a pointer to the BME280 device struct, the I2C instance, and the I2C address as parameters. 
//The function returns an integer status code indicating success or failure of the initialization process.
int bme280_read_all(bme280_t *dev, bme280_readings_t *out); 
//Function to read all sensor data (temperature, pressure, humidity) from the BME280 sensor and store it in the provided output struct. 
//The function takes a pointer to the BME280 device struct and a pointer to the output readings struct as parameters. It returns an integer status code indicating success or failure of the read operation.

#endif