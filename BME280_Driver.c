#include "BME280_Driver.h"
#include "pico/stdlib.h"

//Hardware Constraints for BME280 Chip
#define BME280_ID 0x60 //BME280 Chip ID, used to verify that the sensor is connected and responding correctly
#define BME280_RESET 0xB6 //BME280 Reset Command, used to reset the sensor to its default state
#define BME280_CALIBRATION_DATA_START 0x88 //Starting address for reading calibration data from the BME280 sensor
#define BME280_CALIBRATION_DATA_SECONDARY_START 0xE1 //Starting address for reading additional calibration data from the BME280 sensor (Since there is a gap in the calibration data, we need to read from two different starting addresses)

//Typedef from the Bosch BME280 Datasheet for the compensation functions
typedef int32_t  BME280_S32_t;
typedef uint32_t BME280_U32_t;
typedef int64_t  BME280_S64_t;

//Step 1: I2C Helper Functions
//Function to read a single byte from a specified register of the BME280 sensor over I2C. It takes a pointer to the BME280 device struct and the register address as parameters. The function returns the read byte value.
static int write_reg(bme280_t *dev, uint8_t reg, uint8_t val) {
    uint8_t buf[2] = {reg, val}; //Create a buffer to hold the register address and value to be written
    int ret = i2c_write_blocking(dev->i2c, dev->addr, buf, 2, false); //Write the buffer to the I2C bus
    return (ret == 2) ? 0 : -1; //Return 0 if the write was successful (2 bytes written), otherwise return -1 to indicate an error
}

//Function to read multiple bytes from consecutive registers of the BME280 sensor over I2C. It takes a pointer to the BME280 device struct, the starting register address, a buffer to store the read data, and the number of bytes to read as parameters. 
//The function returns 0 on success and -1 on failure.
static int read_regs(bme280_t *dev, uint8_t start_reg, uint8_t *buf, size_t len) {  //Function to read multiple bytes from consecutive registers of the BME280 sensor over I2C. It takes a pointer to the BME280 device struct, 
                                                                                    //the starting register address, a buffer to store the read data, and the number of bytes to read as parameters.
    // Point to starting register without releasing the I2C bus (nostop = true)
    int ret = i2c_write_blocking(dev->i2c, dev->addr, &start_reg, 1, true); //Write the starting register address to the I2C bus without sending a stop condition
    if (ret != 1) {
        return -1;
    }
    ret = i2c_read_blocking(dev->i2c, dev->addr, buf, len, false);  //Read 'len' consecutive bytes from the I2C bus into the provided buffer and send a stop condition to release the bus
    return (ret == (int)len) ? 0 : -1;  //Return 0 if the read was successful (len bytes read), otherwise return -1 to indicate an error
}

static int read_u8(bme280_t *dev, uint8_t reg, uint8_t *val) {  //Function to read a single byte from a specified register of the BME280 sensor over I2C. It takes a pointer to the BME280 device struct, the register address, 
                                                                //and a pointer to store the read value as parameters.
    return read_regs(dev, reg, val, 1); //Call the read_regs function to read 1 byte from the specified register and store it in the provided value pointer. Return the result of the read operation (0 for success, -1 for failure).
}

//Step 2:  Compensation Functions From the Datasheet - any comments from here until the specified point are provided by Bosch (https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf)

// Returns temperature in DegC, resolution is 0.01 DegC. Output value of “5123” equals 51.23 DegC. 
//t_fine carries fine temperature as global value
BME280_S32_t t_fine;
static BME280_S32_t BME280_compensate_T_int32(bme280_t *dev, BME280_S32_t adc_T) {
    BME280_S32_t var1, var2, T;
    var1 = ((((adc_T>>3) - ((BME280_S32_t)dev->cal.dig_T1<<1))) * ((BME280_S32_t)dev->cal.dig_T2)) >> 11;
    var2 = (((((adc_T>>4) - ((BME280_S32_t)dev->cal.dig_T1)) * ((adc_T>>4) - ((BME280_S32_t)dev->cal.dig_T1))) >>12) * ((BME280_S32_t)dev->cal.dig_T3)) >> 14;
    t_fine = var1 + var2;
    dev->cal.t_fine = t_fine;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

// Returns pressure in Pa as unsigned 32-bit integer in Q24.8 format (24 integer bits and 8 fractional bits). 
// Output value of “24674867” represents 24674867/256 = 96386.2 Pa = 963.862 hPa
static BME280_U32_t BME280_compensate_P_int64(bme280_t *dev, BME280_S32_t adc_P) {
    BME280_S64_t var1, var2, p;
    var1 = ((BME280_S64_t)t_fine) - 128000;
    var2 = var1 * var1 * (BME280_S64_t)dev->cal.dig_P6;
    var2 = var2 + ((var1*(BME280_S64_t)dev->cal.dig_P5)<<17);
    var2 = var2 + (((BME280_S64_t)dev->cal.dig_P4)<<35);
    var1 = ((var1 * var1 * (BME280_S64_t)dev->cal.dig_P3)>>8) + ((var1 * (BME280_S64_t)dev->cal.dig_P2)<<12);
    var1 = (((((BME280_S64_t)1)<<47)+var1))*((BME280_S64_t)dev->cal.dig_P1)>>33;
    if (var1 == 0) {
        return 0; // avoid exception caused by division by zero
    }
    p = 1048576 - adc_P;
    p = (((p<<31)-var2)*3125)/var1;
    var1 = (((BME280_S64_t)dev->cal.dig_P9) * (p>>13) * (p>>13)) >> 25;
    var2 = (((BME280_S64_t)dev->cal.dig_P8) * p)>>19;
    p = ((p + var1 + var2)>>8)+(((BME280_S64_t)dev->cal.dig_P7)<<4);
    return (BME280_U32_t)p;
}

// Returns humidity in %RH as unsigned 32-bit integer in Q22.10 format (22 integer and 10 fractional bits).
// Output value of "47445" represents 47445/1024 = 46.333 %RH
static BME280_U32_t BME280_compensate_H_int32(bme280_t *dev, BME280_S32_t adc_H)
{
    BME280_S32_t v_x1_u32r;
    v_x1_u32r = (dev->cal.t_fine - ((BME280_S32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((BME280_S32_t)dev->cal.dig_H4) << 20) - (((BME280_S32_t)dev->cal.dig_H5) *
        v_x1_u32r)) + ((BME280_S32_t)16384)) >> 15) * (((((((v_x1_u32r *
        ((BME280_S32_t)dev->cal.dig_H6)) >> 10) * (((v_x1_u32r * ((BME280_S32_t)dev->cal.dig_H3)) >> 11) +
        ((BME280_S32_t)32768))) >> 10) + ((BME280_S32_t)2097152)) * ((BME280_S32_t)dev->cal.dig_H2) +
        8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) *
        ((BME280_S32_t)dev->cal.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    return (BME280_U32_t)(v_x1_u32r>>12);
}
// End of the Bosch provided code

int bme280_init(bme280_t *dev, i2c_inst_t *i2c_port, uint8_t i2c_addr) {
    if (dev == NULL || i2c_port == NULL) {
        return -1;
    }

    dev->i2c = i2c_port;
    dev->addr = i2c_addr;

    uint8_t chip_id = 0;
    if (read_u8(dev, REG_CHIP_ID, &chip_id) != 0) {
        return -1;
    }
    if (chip_id != BME280_ID) {
        return -2;
    }

    if (write_reg(dev, REG_RESET, BME280_RESET) != 0) {
        return -1;
    }
    sleep_ms(10);

    uint8_t cal_data1[26]; // Registers 0x88 to 0xA1
    uint8_t cal_data2[7];  // Registers 0xE1 to 0xE7

    if (read_regs(dev, BME280_CALIBRATION_DATA_START, cal_data1, 26) != 0) {
        return -1;
    }
    if (read_regs(dev, BME280_CALIBRATION_DATA_SECONDARY_START, cal_data2, 7) != 0) {
        return -1;
    }

    // Temperature calibration (Little-Endian)
    dev->cal.dig_T1 = (uint16_t)((cal_data1[1] << 8) | cal_data1[0]);
    dev->cal.dig_T2 = (int16_t)((cal_data1[3] << 8) | cal_data1[2]);
    dev->cal.dig_T3 = (int16_t)((cal_data1[5] << 8) | cal_data1[4]);

    // Pressure calibration (Little-Endian)
    dev->cal.dig_P1 = (uint16_t)((cal_data1[7] << 8) | cal_data1[6]);
    dev->cal.dig_P2 = (int16_t)((cal_data1[9] << 8) | cal_data1[8]);
    dev->cal.dig_P3 = (int16_t)((cal_data1[11] << 8) | cal_data1[10]);
    dev->cal.dig_P4 = (int16_t)((cal_data1[13] << 8) | cal_data1[12]);
    dev->cal.dig_P5 = (int16_t)((cal_data1[15] << 8) | cal_data1[14]);
    dev->cal.dig_P6 = (int16_t)((cal_data1[17] << 8) | cal_data1[16]);
    dev->cal.dig_P7 = (int16_t)((cal_data1[19] << 8) | cal_data1[18]);
    dev->cal.dig_P8 = (int16_t)((cal_data1[21] << 8) | cal_data1[20]);
    dev->cal.dig_P9 = (int16_t)((cal_data1[23] << 8) | cal_data1[22]);

    // Humidity calibration (Index 24 is unused register 0xA0)
    dev->cal.dig_H1 = cal_data1[25]; // Register 0xA1
    dev->cal.dig_H2 = (int16_t)((cal_data2[1] << 8) | cal_data2[0]); // 0xE1..0xE2
    dev->cal.dig_H3 = cal_data2[2]; // Register 0xE3

    // dig_H4 and dig_H5 share register 0xE5 (cal_data2[4])
    dev->cal.dig_H4 = (int16_t)((cal_data2[3] << 4) | (cal_data2[4] & 0x0F));
    dev->cal.dig_H5 = (int16_t)((cal_data2[5] << 4) | (cal_data2[4] >> 4));
    dev->cal.dig_H6 = (int8_t)cal_data2[6]; // Register 0xE7

    // Configure sensor oversampling and operating mode (REG_CTRL_HUM must precede REG_CTRL_MEAS)
    if (write_reg(dev, REG_CTRL_HUM, 0x01) != 0) {
        return -1;
    }
    if (write_reg(dev, REG_CONFIG, 0x00) != 0) {
        return -1;
    }
    if (write_reg(dev, REG_CTRL_MEAS, 0x27) != 0) {
        return -1;
    }

    return 0;
}

int bme280_read_all(bme280_t *dev, bme280_readings_t *out) {
    if (dev == NULL || out == NULL) {
        return -1;
    }

    uint8_t raw[8];
    if (read_regs(dev, REG_DATA_START, raw, 8) != 0) {
        return -1;
    }

    // Assemble raw 20-bit and 16-bit unsigned ADC values
    BME280_S32_t adc_P = ((BME280_S32_t)raw[0] << 12) | ((BME280_S32_t)raw[1] << 4) | ((BME280_S32_t)raw[2] >> 4);
    BME280_S32_t adc_T = ((BME280_S32_t)raw[3] << 12) | ((BME280_S32_t)raw[4] << 4) | ((BME280_S32_t)raw[5] >> 4);
    BME280_S32_t adc_H = ((BME280_S32_t)raw[6] << 8)  | (BME280_S32_t)raw[7];

    // Apply exact Bosch datasheet compensation functions (Temperature MUST run first)
    BME280_S32_t temp_raw  = BME280_compensate_T_int32(dev, adc_T);
    BME280_U32_t press_raw = BME280_compensate_P_int64(dev, adc_P);
    BME280_U32_t hum_raw   = BME280_compensate_H_int32(dev, adc_H);

    // Convert fixed-point integers into standard floating-point units
    out->temperature = temp_raw / 100.0f;    // Degrees Celsius
    out->pressure    = press_raw / 256.0f;   // Pascals
    out->humidity    = hum_raw / 1024.0f;    // Relative Humidity (%)

    return 0;
}
