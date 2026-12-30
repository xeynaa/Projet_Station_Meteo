#ifndef CARTE_SD_H
#define CARTE_SD_H

#include "Donnees.h"

/* Etat de la carte (variable sd_ok de l'analyse) :
   1 = derniere operation OK, 0 = carte absente ou erreur. */
extern uint8_t sd_ok;

/* Etape SaveSD :
   - lit la RTC (ReadRTC) et construit une ligne CSV (case vide si -999)
   - si sd_ok == 0 : monte la carte
   - ajoute la ligne a METEO.CSV (en-tete si le fichier est vide), f_sync, f_close
   - met a jour sd_ok
   - RAZ du buffer : toutes les cases de *buffer repassent a -999
   Retourne le nouvel etat de sd_ok. */
uint8_t WriteSD(Mesures_t *buffer);

/* Lit METEO.CSV sur les 2 dernieres heures et remplit les 5 series
   (indice = MesureCourbe_t). Retourne 1 si OK (meme sans donnees), 0 si erreur
   carte (sd_ok passe alors a 0). */
uint8_t ReadSD(Serie_t series[NB_MES]);

void LireCsvDemo(Serie_t series[NB_MES]);

#endif
