#include "Pluviometre.h"
#include "main.h"
#include "tim.h"

#define PLUVIO_MM_PAR_BASCULE   0.2794f   /* mm par basculement de l'auget */

float ReadPluviometre(void){
	float h = PLUVIO_MM_PAR_BASCULE;
	uint32_t compteur = 0;
	float precipitations;

	compteur = htim8.Instance->CNT;   /* nombre de basculements depuis la dernière lecture */
	htim8.Instance->CNT = 0;          /* remise à zéro */

	precipitations = compteur * h;
	return precipitations;
}
