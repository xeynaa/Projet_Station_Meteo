#include "CarteSD.h"
#include "HorlogeRTC.h"
#include "fatfs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOM_FICHIER    "METEO.CSV"
#define ENTETE_CSV     "Date;Heure;Vent_kmh;Temp_C;Hum_pct;Pression_hPa;Direction_deg;Pluie_mm\r\n"
#define NB_COLONNES    8
#define LIGNE_MAX      128
#define QUEUE_FICHIER  49152UL   /* on ne relit que la fin du fichier (48 Ko) */

uint8_t sd_ok = 0;

static FIL fichier;

/* ------------------------------------------------------------------ */
/*  Outils                                                             */
/* ------------------------------------------------------------------ */

/* Taille du tampon de travail de f_mkfs (selon la version de FatFS generee) */
#if defined(FF_MAX_SS)
  #define TAILLE_TRAVAIL  FF_MAX_SS
#else
  #define TAILLE_TRAVAIL  _MAX_SS
#endif

/* Aligne sur 32 octets : le SDMMC avec DMA l'exige sur le STM32F7 */
static uint8_t travail[TAILLE_TRAVAIL] __attribute__((aligned(32)));

static uint8_t SD_Monter(void)
{
  /* opt = 1 : monte tout de suite, pour savoir si la carte est la */
  FRESULT r = f_mount(&SDFatFS, (TCHAR const *)SDPath, 1);

  /* Carte sans systeme de fichiers : on formate UNE seule fois, puis on remonte.
     Si la carte est deja formatee, on n'y touche pas (contrairement a un f_mkfs
     appele a chaque sauvegarde, qui effacerait toutes les donnees). */
  if (r == FR_NO_FILESYSTEM) {
    r = f_mkfs((TCHAR const *)SDPath, FM_ANY, 0, travail, sizeof(travail));
    if (r == FR_OK) {
      r = f_mount(&SDFatFS, (TCHAR const *)SDPath, 1);
    }
  }
  return (r == FR_OK) ? 1 : 0;
}

/* Ajoute v avec "dec" decimales en p (rien si v est absente). Retourne la fin. */
static char *Ecrire_Nombre(char *p, float v, uint8_t dec)
{
  static const uint32_t puiss[5] = {1, 10, 100, 1000, 10000};
  uint32_t x;
  const char *signe = "";

  if (v <= -998.0f) {
    return p;
  }
  if (v < 0.0f) {
    signe = "-";
    v = -v;
  }
  x = (uint32_t)(v * (float)puiss[dec] + 0.5f);
  p += sprintf(p, "%s%lu.%0*lu", signe,
               (unsigned long)(x / puiss[dec]), (int)dec,
               (unsigned long)(x % puiss[dec]));
  return p;
}

static void Construire_Ligne(char *ligne, const DateHeure_t *d, const Mesures_t *m)
{
  char *p = ligne;

  p += sprintf(p, "%02u/%02u/%04u;%02u:%02u:%02u;",
               d->jour, d->mois, d->annee, d->heure, d->minute, d->seconde);
  p = Ecrire_Nombre(p, m->vent, 1);   *p++ = ';';
  p = Ecrire_Nombre(p, m->temp, 2);   *p++ = ';';
  p = Ecrire_Nombre(p, m->hum,  2);   *p++ = ';';
  p = Ecrire_Nombre(p, m->pres, 2);   *p++ = ';';
  p = Ecrire_Nombre(p, m->dir,  1);   *p++ = ';';
  p = Ecrire_Nombre(p, m->pluie, 4);
  *p++ = '\r';
  *p++ = '\n';
  *p   = '\0';
}

/* Secondes ecoulees depuis le 01/01/2000 00:00:00 */
static uint32_t Secondes(uint16_t an, uint8_t mois, uint8_t jour,
                         uint8_t h, uint8_t mi, uint8_t s)
{
  int32_t y = an, m = mois;
  int32_t era, yoe, doy, doe, jours;

  if (m <= 2) {
    y -= 1;
  }
  era = y / 400;
  yoe = y - era * 400;
  doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + jour - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  jours = era * 146097 + doe - 719468 - 10957;   /* 10957 j entre 1970 et 2000 */

  return (uint32_t)jours * 86400UL + (uint32_t)h * 3600UL + (uint32_t)mi * 60UL + s;
}

static void Ajouter(Serie_t *s, uint32_t t, float v)
{
  if (s->n >= SERIE_MAX) {                 /* serie pleine : on perd le plus ancien */
    memmove(&s->t[0], &s->t[1], (SERIE_MAX - 1) * sizeof(s->t[0]));
    memmove(&s->v[0], &s->v[1], (SERIE_MAX - 1) * sizeof(s->v[0]));
    s->n = SERIE_MAX - 1;
  }
  s->t[s->n] = (uint16_t)t;
  s->v[s->n] = v;
  s->n++;
}

/* Colonne du CSV -> serie (-1 = pas tracee) */
static int8_t Serie_De_Colonne(uint8_t col)
{
  switch (col) {
    case 2: return MES_VENT;
    case 3: return MES_TEMP;
    case 4: return MES_HUM;
    case 5: return MES_PRES;
    case 7: return MES_PLUIE;
    default: return -1;
  }
}

/* Traite une ligne du CSV (modifiee sur place). */
static void Traiter_Ligne(char *ligne, Serie_t series[NB_MES],
                          uint32_t debut_fenetre, uint32_t maintenant)
{
  char *champ[NB_COLONNES];
  uint8_t nb = 0;
  char *p = ligne;
  unsigned j, mo, a, h, mi, s;
  uint32_t ts;
  uint8_t c;
  int8_t k;

  /* decoupe en colonnes sur ';' */
  champ[nb++] = p;
  while (*p != '\0' && nb < NB_COLONNES) {
    if (*p == ';') {
      *p = '\0';
      champ[nb++] = p + 1;
    }
    p++;
  }
  if (nb < NB_COLONNES) {
    return;                                   /* ligne incomplete ou en-tete */
  }
  if (sscanf(champ[0], "%u/%u/%u", &j, &mo, &a) != 3) return;   /* en-tete ignore */
  if (sscanf(champ[1], "%u:%u:%u", &h, &mi, &s) != 3) return;
  if (mo < 1 || mo > 12 || j < 1 || j > 31 || a < 2000 || a > 2099) return;

  ts = Secondes((uint16_t)a, (uint8_t)mo, (uint8_t)j, (uint8_t)h, (uint8_t)mi, (uint8_t)s);
  if (ts < debut_fenetre || ts > maintenant + 60UL) {
    return;                                   /* hors des 2 dernieres heures */
  }

  for (c = 2; c < NB_COLONNES; c++) {
    k = Serie_De_Colonne(c);
    if (k < 0 || champ[c][0] == '\0') {
      continue;                               /* colonne non tracee ou case vide */
    }
    Ajouter(&series[k], ts - debut_fenetre, strtof(champ[c], NULL));
  }
}



/* ------------------------------------------------------------------ */
/*  WriteSD                                                            */
/* ------------------------------------------------------------------ */

uint8_t WriteSD(Mesures_t *buffer)
{
  char ligne[LIGNE_MAX];
  DateHeure_t dh;
  UINT ecrit = 0;
  UINT longueur;
  FRESULT r;
  uint8_t ok = 0;

  /* 1. Lire la RTC et construire la ligne CSV */
  ReadRTC(&dh);
  Construire_Ligne(ligne, &dh, buffer);
  longueur = (UINT)strlen(ligne);

  /* 2. Monter la carte si besoin */
  if (sd_ok || SD_Monter()) {
    /* 3. Ouvrir en ajout, en-tete si vide, ecrire, synchroniser, fermer */
    if (f_open(&fichier, NOM_FICHIER, FA_OPEN_APPEND | FA_WRITE) == FR_OK) {
      r = FR_OK;
      if (f_size(&fichier) == 0) {
        r = f_write(&fichier, ENTETE_CSV, (UINT)strlen(ENTETE_CSV), &ecrit);
      }
      if (r == FR_OK) {
        r = f_write(&fichier, ligne, longueur, &ecrit);
      }
      if (r == FR_OK && ecrit == longueur) {
        r = f_sync(&fichier);
      } else {
        r = FR_DISK_ERR;
      }
      f_close(&fichier);
      ok = (r == FR_OK) ? 1 : 0;
    }
  }

  /* 4. sd_ok */
  sd_ok = ok;

  /* 5. RAZ du buffer (la ligne est perdue si l'ecriture a echoue) */
  Mesures_RAZ(buffer);

  return sd_ok;
}

/* ------------------------------------------------------------------ */
/*  ReadSD                                                             */
/* ------------------------------------------------------------------ */

uint8_t ReadSD(Serie_t series[NB_MES])
{
  static char tampon[512];
  char ligne[LIGNE_MAX];
  uint16_t lg = 0;
  uint8_t ignorer;
  DateHeure_t dh;
  uint32_t maintenant, debut_fenetre;
  FSIZE_t taille, debut;
  UINT lu, i;
  FRESULT r;
  uint8_t k;

  for (k = 0; k < NB_MES; k++) {
    series[k].n = 0;
  }

  if (!sd_ok && !SD_Monter()) {
    sd_ok = 0;
    return 0;
  }

  r = f_open(&fichier, NOM_FICHIER, FA_READ);
  if (r == FR_NO_FILE) {
    sd_ok = 1;                      /* carte presente, rien d'enregistre encore */
    return 1;
  }
  if (r != FR_OK) {
    sd_ok = 0;
    return 0;
  }

  ReadRTC(&dh);
  maintenant = Secondes(dh.annee, dh.mois, dh.jour, dh.heure, dh.minute, dh.seconde);
  debut_fenetre = (maintenant > FENETRE_S) ? (maintenant - FENETRE_S) : 0;

  /* On saute directement vers la fin du fichier */
  taille = f_size(&fichier);
  debut  = (taille > QUEUE_FICHIER) ? (taille - QUEUE_FICHIER) : 0;
  r = FR_OK;
  if (debut > 0) {
    r = f_lseek(&fichier, debut);
  }
  ignorer = (debut > 0) ? 1 : 0;    /* la 1ere ligne est coupee : on la jette */

  while (r == FR_OK) {
    r = f_read(&fichier, tampon, sizeof(tampon), &lu);
    if (r != FR_OK || lu == 0) {
      break;
    }
    for (i = 0; i < lu; i++) {
      char c = tampon[i];
      if (c == '\n') {
        ligne[lg] = '\0';
        if (!ignorer) {
          Traiter_Ligne(ligne, series, debut_fenetre, maintenant);
        }
        ignorer = 0;
        lg = 0;
      } else if (c != '\r') {
        if (lg < (LIGNE_MAX - 1)) {
          ligne[lg++] = c;
        }
      }
    }
  }
  f_close(&fichier);

  sd_ok = (r == FR_OK) ? 1 : 0;
  return sd_ok;
}
