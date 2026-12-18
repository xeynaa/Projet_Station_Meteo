#ifndef CLAVIER_H
#define CLAVIER_H

#include "Donnees.h"

/* Init Peripheriques du clavier tactile : tactile (BSP TS), etat initial de
   l'interface (page 0, champs de reglage lus dans la RTC, changement = 1) et
   demarrage du timer 6 (20 ms) seul. A appeler apres InitAffichage().
   Retourne 1 si OK, 0 sinon. */
uint8_t InitClavier(EtatIHM_t *ihm);

/* GRAFCET Clavier : a appeler en boucle. Agit toutes les 20 ms (FlagTimer6).
   Lit le tactile, detecte l'appui (front montant), trouve le bouton touche
   (zones fournies par Affichage_Zones) et met a jour *ihm :
   - page 0 : boutons +/- sur les champs de reglage ;
              Valider : MAJ RTC, demarrage des timers 2, 5, 7 et des compteurs
              TIM3/TIM8, premiere mesure, puis page 1
   - page 1 : bouton courbes -> page 2
   - page 2 : boutons de mesure -> mesure_courbe ; bouton temps reel -> page 1
   Met ihm->changement a 1 a chaque modification. */
void Clavier(EtatIHM_t *ihm);

#endif
