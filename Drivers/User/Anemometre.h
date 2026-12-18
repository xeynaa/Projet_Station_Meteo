#ifndef ANEMOMETRE_H
#define ANEMOMETRE_H

/* Vitesse du vent en km/h, mesurée sur la fenêtre depuis la dernière lecture.
   Remet le compteur TIM3 à zéro. */
float ReadAnemometre(void);

#endif
