#include "Girouette.h"
#include "main.h"
#include <stdlib.h>
extern ADC_HandleTypeDef hadc3;

#define GIR_NB_ECH   16       /* nombre de mesures ADC moyennées (réduit le bruit) */
#define GIR_R_PULL   6100     /* ohms : la résistance externe 6.1 kΩ entre 3,3 V et PA0 */
#define GIR_TOL      50       /* écart max toléré (en LSB ADC) entre la mesure et la
                                valeur attendue ; au-delà, on considère la mesure invalide */

/* Résistance de la girouette (en ohms) pour chacune des 16 positions.
   L'indice i correspond à l'angle i * 22,5°.
   ATTENTION : valeurs recopiées de mémoire, à vérifier avec le tableau de la datasheet. */
static const uint32_t girouette_res[16] = {
    33000,  6570,  8200,   891,
     1000,   688,  2200,  1410,
     3900,  3140, 16000, 14120,
   120000, 42120, 64900, 21880
};



float ReadGirouette(){


  uint16_t somme=0;
  float moyenne=0;
  uint8_t res_proche=0;
  float angle;
  uint16_t ecart = 65535;

  for(uint8_t i=0;i < GIR_NB_ECH;i++){
	  if (HAL_ADC_Start(&hadc3) != HAL_OK){
	      return -999.0;
	    }

	  /* Attend la fin de la conversion (on "scrute" le drapeau EOC).
		 5 = timeout en ms : une conversion dure ~20 µs, donc si on dépasse 5 ms,
		 c'est qu'il y a un problème, et on évite de bloquer le programme. */
	  if (HAL_ADC_PollForConversion(&hadc3, 5) != HAL_OK) {
		  HAL_ADC_Stop(&hadc3);
		  return -999.0;
	  }

  	  somme += HAL_ADC_GetValue(&hadc3);
  	  HAL_ADC_Stop(&hadc3);
  }



  moyenne=somme/GIR_NB_ECH;


  for(uint8_t i=0;i < 16;i++){
    if (abs(4095*girouette_res[i]/(GIR_R_PULL+girouette_res[i])-moyenne)<ecart){
      ecart = abs(4095*girouette_res[i]/(GIR_R_PULL+girouette_res[i])-moyenne);
      res_proche=i;
    }
  }
  if(ecart<GIR_TOL){
	  angle=res_proche*22.5;
	  return angle;
  }
  else
	  return -999.0;
}
