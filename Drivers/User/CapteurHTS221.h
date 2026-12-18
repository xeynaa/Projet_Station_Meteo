#ifndef CAPTEUR_HTS221_H
#define CAPTEUR_HTS221_H

#include <stdint.h>



uint8_t HTS221_Init(void);             /* 1 = OK, 0 = capteur absent */
float   HTS221_TemperatureRead(void);  /* LPS22HH_TEMP_ERROR si pas de donnée prête */
float   HTS221_HumidityRead(void);     /* LPS22HH_PRESS_ERROR si pas de donnée prête */

#endif
