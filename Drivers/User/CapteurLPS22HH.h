#ifndef CAPTEUR_LPS22HH_H
#define CAPTEUR_LPS22HH_H

#include <stdint.h>



uint8_t LPS22HH_Init(void);             /* 1 = OK, 0 = capteur absent */
float   LPS22HH_TemperatureRead(void);  /* LPS22HH_TEMP_ERROR si pas de donnée prête */
float   LPS22HH_PressureRead(void);     /* LPS22HH_PRESS_ERROR si pas de donnée prête */

#endif
