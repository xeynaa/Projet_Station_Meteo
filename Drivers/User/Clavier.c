#include "Clavier.h"
#include "main.h"
#include "tim.h"
#include "HorlogeRTC.h"
#include "Affichage.h"
#include "stm32746g_discovery_ts.h"

/* Flags poses par les interruptions des timers (definis dans main.c) */
extern volatile uint8_t flag_timer6;
extern volatile uint8_t flag_timer7;

static uint8_t touche_precedente = 0;

/* Bouton dessine sous le doigt en (x, y), BTN_AUCUN sinon */
static Bouton_t Bouton_Touche(uint8_t page, uint16_t x, uint16_t y)
{
  uint8_t nb, i;
  const Zone_t *z = Affichage_Zones(page, &nb);

  for (i = 0; i < nb; i++) {
    if (x >= z[i].x && x < (z[i].x + z[i].w) && y >= z[i].y && y < (z[i].y + z[i].h)) {
      return z[i].id;
    }
  }
  return BTN_AUCUN;
}

uint8_t InitClavier(EtatIHM_t *ihm)
{
  if (BSP_TS_Init(ECRAN_LARGEUR, ECRAN_HAUTEUR) != TS_OK) {
    return 0;
  }

  ihm->page = PAGE_REGLAGE;
  ihm->mesure_courbe = MES_TEMP;
  ihm->changement = 1;                       /* dessine la page 0 au demarrage */
  touche_precedente = 0;

  ReadRTC(&ihm->reglage);                    /* les champs partent de l'heure de la RTC */
  ihm->reglage.seconde = 0;

  __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);   /* evite une interruption parasite */
  HAL_TIM_Base_Start_IT(&htim6);             /* Init Peripheriques : uniquement le timer 6 */

  return 1;
}

/* Etape "Valider" : MAJ RTC, initialiser les autres timers, premiere mesure */
static uint8_t Valider(DateHeure_t *reglage)
{
  reglage->seconde = 0;
  if (!UpdateRTC(reglage)) {                 /* 0 si la date n'existe pas (ex : 31/04) */
    return 0;
  }

  /* compteurs des capteurs SparkFun (anemometre TIM3, pluviometre TIM8) */
  HAL_TIM_Base_Init(&htim3);
  HAL_TIM_Base_Init(&htim8);
  HAL_TIM_Base_Init(&htim2);
  HAL_TIM_Base_Init(&htim5);
  HAL_TIM_Base_Init(&htim7);
  __HAL_TIM_SET_COUNTER(&htim3, 0);
  __HAL_TIM_SET_COUNTER(&htim8, 0);
  HAL_TIM_Base_Start(&htim3);
  HAL_TIM_Base_Start(&htim8);

  /* timers 2 (1 min), 5 (10 min) et 7 (20 s) */
  __HAL_TIM_SET_COUNTER(&htim2, 0);
  __HAL_TIM_SET_COUNTER(&htim5, 0);
  __HAL_TIM_SET_COUNTER(&htim7, 0);
  __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
  __HAL_TIM_CLEAR_FLAG(&htim5, TIM_FLAG_UPDATE);
  __HAL_TIM_CLEAR_FLAG(&htim7, TIM_FLAG_UPDATE);
  HAL_TIM_Base_Start_IT(&htim2);
  HAL_TIM_Base_Start_IT(&htim5);
  HAL_TIM_Base_Start_IT(&htim7);

  /* premiere mesure : temperature / humidite / pression tout de suite */
  flag_timer7 = 1;

  return 1;
}

void Clavier(EtatIHM_t *ihm)
{
  TS_StateTypeDef TS_State;
  uint8_t appui;
  Bouton_t bouton;
  DateHeure_t *r = &ihm->reglage;

  if (!flag_timer6) {
    return;
  }

  /* Lecture du tactile en polling */
  BSP_TS_GetState(&TS_State);

  /* appui = touche_detectee && !touche_precedente (un seul appui par pression) */
  appui = (TS_State.touchDetected && !touche_precedente) ? 1 : 0;
  touche_precedente = TS_State.touchDetected;

  if (appui) {
    bouton = Bouton_Touche(ihm->page, TS_State.touchX[0], TS_State.touchY[0]);

    switch (ihm->page) {
      /* ---------- Page 0 : mise a l'heure ---------- */
      case PAGE_REGLAGE:
        switch (bouton) {
          /* Bouton + ou - : incrementer ou descendre la variable en question */
          case BTN_JOUR_PLUS:   r->jour   = (r->jour   >= 31)   ? 1    : r->jour + 1;   ihm->changement = 1; break;
          case BTN_JOUR_MOINS:  r->jour   = (r->jour   <= 1)    ? 31   : r->jour - 1;   ihm->changement = 1; break;
          case BTN_MOIS_PLUS:   r->mois   = (r->mois   >= 12)   ? 1    : r->mois + 1;   ihm->changement = 1; break;
          case BTN_MOIS_MOINS:  r->mois   = (r->mois   <= 1)    ? 12   : r->mois - 1;   ihm->changement = 1; break;
          case BTN_ANNEE_PLUS:  r->annee  = (r->annee  >= 2099) ? 2000 : r->annee + 1;  ihm->changement = 1; break;
          case BTN_ANNEE_MOINS: r->annee  = (r->annee  <= 2000) ? 2099 : r->annee - 1;  ihm->changement = 1; break;
          case BTN_HEURE_PLUS:  r->heure  = (r->heure  >= 23)   ? 0    : r->heure + 1;  ihm->changement = 1; break;
          case BTN_HEURE_MOINS: r->heure  = (r->heure  == 0)    ? 23   : r->heure - 1;  ihm->changement = 1; break;
          case BTN_MIN_PLUS:    r->minute = (r->minute >= 59)   ? 0    : r->minute + 1; ihm->changement = 1; break;
          case BTN_MIN_MOINS:   r->minute = (r->minute == 0)    ? 59   : r->minute - 1; ihm->changement = 1; break;

          /* Bouton valider */
          case BTN_VALIDER:
            if (Valider(r)) {
              ihm->page = PAGE_TEMPS_REEL;
              ihm->changement = 1;
            }
            break;

          default:                           /* aucun bouton */
            break;
        }
        break;

      /* ---------- Page 1 : valeurs en temps reel ---------- */
      case PAGE_TEMPS_REEL:
        if (bouton == BTN_COURBES) {
          ihm->page = PAGE_COURBES;
          ihm->changement = 1;
        }
        break;

      /* ---------- Page 2 : courbes ---------- */
      case PAGE_COURBES:
        switch (bouton) {
          /* Bouton de metrologie : on prend la mesure correspondant au bouton touche */
          case BTN_MES_TEMP:
          case BTN_MES_HUM:
          case BTN_MES_PRES:
          case BTN_MES_VENT:
          case BTN_MES_PLUIE:
            ihm->mesure_courbe = (MesureCourbe_t)(bouton - BTN_MES_TEMP);
            ihm->changement = 1;
            break;

          /* Bouton temps reel */
          case BTN_TEMPS_REEL:
            ihm->page = PAGE_TEMPS_REEL;
            ihm->changement = 1;
            break;

          default:                           /* aucun bouton */
            break;
        }
        break;

      default:
        break;
    }
  }

  flag_timer6 = 0;
}
