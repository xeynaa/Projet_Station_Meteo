#include "Anemometre.h"
#include "main.h"
#include "tim.h"

#define ANEMO_KMH_PAR_HZ   2.4f    /* 1 impulsion par seconde = 2,4 km/h */
#define ANEMO_FENETRE_S    600.0f  /* durée entre deux lectures (TIM5 = 10 min) */

float ReadAnemometre(void){
	float vitesse;
	uint32_t compteur = 0;

	compteur = htim3.Instance->CNT;   /* nombre d'impulsions depuis la dernière lecture */
	htim3.Instance->CNT = 0;          /* remise à zéro pour la prochaine fenêtre */

	vitesse = compteur * ANEMO_KMH_PAR_HZ / ANEMO_FENETRE_S;
	return vitesse;
}
