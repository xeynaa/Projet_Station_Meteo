#ifndef DONNEES_H
#define DONNEES_H

#include <stdint.h>

/* Valeur d'une mesure absente / invalide (convention de l'analyse) */
#define MESURE_ABSENTE   (-999.0f)

/* Date et heure (cases RTC1 et RTC2 de l'analyse) */
typedef struct {
  uint16_t annee;     /* 2000 a 2099 */
  uint8_t  mois;      /* 1 a 12 */
  uint8_t  jour;      /* 1 a 31 */
  uint8_t  heure;     /* 0 a 23 */
  uint8_t  minute;    /* 0 a 59 */
  uint8_t  seconde;   /* 0 a 59 */
} DateHeure_t;

/* Une case par capteur (Organisation de donnees) */
typedef struct {
  float vent;    /* Anemo     : km/h  */
  float temp;    /* Temp      : C     */
  float hum;     /* Humidite  : %     */
  float pres;    /* Pression  : hPa   */
  float dir;     /* Girouette : degres, 0 = nord, sens horaire */
  float pluie;   /* Pluvio    : mm    */
} Mesures_t;

/* Les 5 mesures que l'on peut tracer (page 2 de l'ecran) */
typedef enum {
  MES_TEMP = 0,
  MES_HUM,
  MES_PRES,
  MES_VENT,
  MES_PLUIE,
  NB_MES
} MesureCourbe_t;

/* Etat de l'interface (variables Page, mesure_courbe, changement de l'analyse
   + champs de la page 0). Ecrit par Clavier(), lu par Ecran(). */
typedef struct {
  uint8_t        page;            /* 0 = reglage, 1 = temps reel, 2 = courbes */
  MesureCourbe_t mesure_courbe;
  uint8_t        changement;      /* 1 : l'ecran doit etre redessine */
  DateHeure_t    reglage;         /* champs de la page 0 */
} EtatIHM_t;

/* Serie (heure, valeur) lue dans la carte SD sur les 2 dernieres heures.
   t[i] = secondes ecoulees depuis le debut de la fenetre (maintenant - 2 h),
   donc 0 a 7200. */
#define SERIE_MAX   400
#define FENETRE_S   7200

typedef struct {
  uint16_t n;
  uint16_t t[SERIE_MAX];
  float    v[SERIE_MAX];
} Serie_t;

/* Remet toutes les cases a -999 ("RAZ du buffer") */
static inline void Mesures_RAZ(Mesures_t *m)
{
  m->vent  = MESURE_ABSENTE;
  m->temp  = MESURE_ABSENTE;
  m->hum   = MESURE_ABSENTE;
  m->pres  = MESURE_ABSENTE;
  m->dir   = MESURE_ABSENTE;
  m->pluie = MESURE_ABSENTE;
}

#endif
