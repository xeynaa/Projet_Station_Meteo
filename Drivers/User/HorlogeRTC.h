#ifndef HORLOGE_RTC_H
#define HORLOGE_RTC_H

#include "Donnees.h"

/* Mise a jour de la RTC (etape "MAJ RTC" du bouton Valider).
   Retourne 1 si la RTC a ete mise a jour, 0 si la date/heure est invalide
   (ex : 31/02) ou si le HAL refuse : dans ce cas la RTC n'est pas modifiee. */
uint8_t UpdateRTC(const DateHeure_t *dh);

/* Lecture de la RTC : GetTime puis GetDate (ordre imposé par le HAL). */
void ReadRTC(DateHeure_t *dh);

#endif
