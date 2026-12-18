#ifndef PLUVIOMETRE_H
#define PLUVIOMETRE_H

/* Hauteur de pluie en mm tombée depuis la dernière lecture.
   Remet le compteur TIM8 à zéro. */
float ReadPluviometre(void);

#endif
