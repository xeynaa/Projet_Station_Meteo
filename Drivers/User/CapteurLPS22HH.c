
#include "CapteurLPS22HH.h"
#include <string.h>
#include <stdio.h>
#include "lps22hh_reg.h"

#include "stm32f7xx_hal.h"
#include "usart.h"
#include "gpio.h"
#include "i2c.h"

/* Private macro -------------------------------------------------------------*/
#define    BOOT_TIME        5 //ms

#define TX_BUF_DIM          1000

/* Private variables ---------------------------------------------------------*/
static uint32_t data_raw_pressure;
static int16_t data_raw_temperature;
static float_t pressure_hPa;
static float_t temperature_degC;
static uint8_t whoamI, rst;
static stmdev_ctx_t dev_ctx;

/* Private functions ---------------------------------------------------------*/

/*
 *   WARNING:
 *   Functions declare in this section are defined at the end of this file
 *   and are strictly related to the hardware platform used.
 *
 */

static int32_t platform_write(void *handle, uint8_t reg, const uint8_t *bufp,
                              uint16_t len);
static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp,
                             uint16_t len);


static void platform_delay(uint32_t ms);


/*
 * @brief  Write generic device register (platform dependent)
 *
 * @param  handle    customizable argument. In this examples is used in
 *                   order to select the correct sensor bus handler.
 * @param  reg       register to write
 * @param  bufp      pointer to data to write in register reg
 * @param  len       number of consecutive register to write
 *
 */
static int32_t platform_write(void *handle, uint8_t reg, const uint8_t *bufp,
                              uint16_t len)
{
  HAL_I2C_Mem_Write(handle, LPS22HH_I2C_ADD_H, reg,
                    I2C_MEMADD_SIZE_8BIT, (uint8_t*) bufp, len, 1000);

  return 0;
}

/*
 * @brief  Read generic device register (platform dependent)
 *
 * @param  handle    customizable argument. In this examples is used in
 *                   order to select the correct sensor bus handler.
 * @param  reg       register to read
 * @param  bufp      pointer to buffer that store the data read
 * @param  len       number of consecutive register to read
 *
 */
static int32_t platform_read(void *handle, uint8_t reg, uint8_t *bufp,
                             uint16_t len)
{

  HAL_I2C_Mem_Read(handle, LPS22HH_I2C_ADD_H, reg,
                   I2C_MEMADD_SIZE_8BIT, bufp, len, 1000);

  return 0;
}



/*
 * @brief  platform specific delay (platform dependent)
 *
 * @param  ms        delay in ms
 *
 */
static void platform_delay(uint32_t ms)
{

  HAL_Delay(ms);

}

uint8_t LPS22HH_Init(void){

  uint32_t timeout = 100;
  /* Initialize mems driver interface */
  dev_ctx.write_reg = platform_write;
  dev_ctx.read_reg = platform_read;
  dev_ctx.mdelay = platform_delay;
  dev_ctx.handle = &hi2c1;
  /* Initialize platform specific hardware */

  /* Wait sensor boot time */
  platform_delay(BOOT_TIME);
  /* Check device ID */
  whoamI = 0;
  lps22hh_device_id_get(&dev_ctx, &whoamI);

  if ( whoamI != LPS22HH_ID )
    return 0; /*manage here device not found */

  /* Restore default configuration */
  lps22hh_reset_set(&dev_ctx, PROPERTY_ENABLE);

  do {
    lps22hh_reset_get(&dev_ctx, &rst);
  } while (rst && --timeout);
  if (rst){
    return 0;
  }
  /* Enable Block Data Update */
  lps22hh_block_data_update_set(&dev_ctx, PROPERTY_ENABLE);
  /* Set Output Data Rate */
  lps22hh_data_rate_set(&dev_ctx, LPS22HH_1_Hz_LOW_NOISE);
  return 1;

}


float LPS22HH_PressureRead(void){
  lps22hh_status_t status;
  lps22hh_read_reg(&dev_ctx, LPS22HH_STATUS, (uint8_t *)&status, 1);
  if (status.p_da) {
    memset(&data_raw_pressure, 0x00, sizeof(uint32_t));
    lps22hh_pressure_raw_get(&dev_ctx, &data_raw_pressure);
    pressure_hPa = lps22hh_from_lsb_to_hpa( data_raw_pressure);
    return pressure_hPa;
    }
  else {
    return -999.0f;
  }
}

float LPS22HH_TemperatureRead(void){
  lps22hh_status_t status;
  lps22hh_read_reg(&dev_ctx, LPS22HH_STATUS, (uint8_t *)&status, 1);

  if (status.t_da) {
    memset(&data_raw_temperature, 0x00, sizeof(int16_t));
    lps22hh_temperature_raw_get(&dev_ctx, &data_raw_temperature);
    temperature_degC = lps22hh_from_lsb_to_celsius( data_raw_temperature );
    return temperature_degC;
  }
  else {
    return -999.0f;
  }
}


