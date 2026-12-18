#ifndef TEST_CAPTEURS_H
#define TEST_CAPTEURS_H

#include <stdint.h>

/* Initialise ce qui n'est pas géré par les MX_..._Init de CubeMX :
   - écran (BSP LCD + SDRAM) et tactile (BSP TS)
   - capteurs I2C HTS221 et LPS22HH
   - démarrage des compteurs TIM3 (anémomètre) et TIM8 (pluviomètre)
   Dessine l'écran de test avec son bouton.
   Retourne 1 si tout est OK, 0 sinon (écran/tactile ou capteur absent). */
uint8_t Test_Init(void);

/* À appeler en boucle dans le while(1) du main (non bloquante).
   Surveille le tactile toutes les 20 ms. À chaque appui sur le bouton,
   lit tous les capteurs et affiche les valeurs. Les impulsions affichées sont
   celles comptées depuis l'appui précédent (les compteurs sont remis à zéro). */
void Test_Affichage(void);

#endif
