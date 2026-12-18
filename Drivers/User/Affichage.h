#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include "Donnees.h"

/* Pages de l'analyse */
#define PAGE_REGLAGE      0   /* page 0 : mise a l'heure            */
#define PAGE_TEMPS_REEL   1   /* page 1 : valeurs des capteurs      */
#define PAGE_COURBES      2   /* page 2 : courbes des 2 dernieres h */

/* Boutons tactiles. Les 5 boutons de mesure sont dans le meme ordre que
   MesureCourbe_t : mesure = bouton - BTN_MES_TEMP. */
typedef enum {
  BTN_AUCUN = 0,
  BTN_JOUR_PLUS,  BTN_JOUR_MOINS,
  BTN_MOIS_PLUS,  BTN_MOIS_MOINS,
  BTN_ANNEE_PLUS, BTN_ANNEE_MOINS,
  BTN_HEURE_PLUS, BTN_HEURE_MOINS,
  BTN_MIN_PLUS,   BTN_MIN_MOINS,
  BTN_VALIDER,
  BTN_COURBES,
  BTN_TEMPS_REEL,
  BTN_MES_TEMP, BTN_MES_HUM, BTN_MES_PRES, BTN_MES_VENT, BTN_MES_PLUIE
} Bouton_t;

#define ECRAN_LARGEUR   480
#define ECRAN_HAUTEUR   272

/* Initialise l'ecran (BSP LCD + SDRAM). Retourne 1 si OK. */
uint8_t InitAffichage(void);

/* Etape "Ecran" : dessine la page demandee.
   - page 0 : champs de reglage lus dans *reglage
   - page 1 : cartes lues dans *valeurs (-999 affiche "--"), rose des vents, heure RTC
   - page 2 : lit METEO.CSV (ReadSD) seulement a l'entree sur la page, puis trace
              la courbe de mesure_courbe ("Carte SD absente" si sd_ok == 0)
   Le fond n'est redessine que si la page a change (page_affichee, initialisee
   a 255 pour forcer le premier dessin). A appeler quand changement == 1 ;
   remettre changement a 0 apres l'appel. */
void RefreshAffichage(uint8_t page, MesureCourbe_t mesure_courbe,
                      const Mesures_t *valeurs, const DateHeure_t *reglage);

/* GRAFCET Ecran : a appeler en boucle. Si ihm->changement == 1, redessine la
   page de l'etat ihm avec RefreshAffichage() puis remet changement a 0.
   valeurs = struct des mesures valides affichees sur la page 1. */
void Ecran(EtatIHM_t *ihm, const Mesures_t *valeurs);

/* Zone tactile d'un bouton dessine */
typedef struct {
  Bouton_t id;
  uint16_t x, y, w, h;
} Zone_t;

/* Liste des boutons dessines sur une page, avec leurs rectangles exacts (ce sont
   les memes que ceux du dessin). Le clavier s'en sert pour savoir quel bouton
   est touche. *nb recoit le nombre de zones. */
const Zone_t *Affichage_Zones(uint8_t page, uint8_t *nb);

#endif
