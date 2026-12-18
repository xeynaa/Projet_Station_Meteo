#include "TestCapteurs.h"
#include "main.h"
#include "tim.h"
#include <stdio.h>
#include <string.h>

#include "stm32746g_discovery_lcd.h"
#include "stm32746g_discovery_ts.h"
#include "CapteurHTS221.h"
#include "CapteurLPS22HH.h"
#include "Girouette.h"
#include "Anemometre.h"
#include "Pluviometre.h"

/* Constantes de vos bibliothèques (Anemometre.c et Pluviometre.c),
   utilisées pour retrouver le nombre d'impulsions. À garder identiques. */
#define ANEMO_KMH_PAR_HZ        2.4f
#define ANEMO_FENETRE_S         600.0f
#define PLUVIO_MM_PAR_BASCULE   0.2794f

/* ---- Mise en page (écran 480 x 272) ---- */
#define BTN_X   140
#define BTN_Y   212
#define BTN_W   200
#define BTN_H    50
#define LIGNE_X  10
#define LIGNE_Y0 34     /* y de la première ligne de valeurs */
#define LIGNE_DY 28     /* espace entre deux lignes */
#define NB_CAR   30     /* largeur d'une ligne (police 20 : 14 px par caractère) */

static uint8_t hts_ok = 0;
static uint8_t lps_ok = 0;

/* Écrit un float avec 1 décimale sans utiliser printf("%f")
   (qui demande une option de l'éditeur de liens). -999 -> "--" */
static void Format1(char *out, float v)
{
  int32_t x;
  const char *signe = "";

  if (v <= -998.0f) {
    strcpy(out, "--");
    return;
  }
  x = (int32_t)(v * 10.0f + (v >= 0.0f ? 0.5f : -0.5f));
  if (x < 0) {
    signe = "-";
    x = -x;
  }
  sprintf(out, "%s%ld.%ld", signe, (long)(x / 10), (long)(x % 10));
}

/* Affiche une ligne de texte à la ligne k (complétée par des espaces
   pour effacer l'ancien contenu) */
static void Ligne(uint8_t k, const char *texte)
{
  char buf[NB_CAR + 4];
  snprintf(buf, sizeof(buf), "%-*s", NB_CAR, texte);
  BSP_LCD_DisplayStringAt(LIGNE_X, LIGNE_Y0 + LIGNE_DY * k, (uint8_t *)buf, LEFT_MODE);
}

static void Dessiner_Bouton(uint8_t appuye)
{
  BSP_LCD_SetTextColor(appuye ? LCD_COLOR_GREEN : LCD_COLOR_DARKBLUE);
  BSP_LCD_FillRect(BTN_X, BTN_Y, BTN_W, BTN_H);
  BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
  BSP_LCD_DrawRect(BTN_X, BTN_Y, BTN_W, BTN_H);
  BSP_LCD_SetBackColor(appuye ? LCD_COLOR_GREEN : LCD_COLOR_DARKBLUE);
  BSP_LCD_DisplayStringAt(BTN_X + 20, BTN_Y + 16, (uint8_t *)"LIRE CAPTEURS", LEFT_MODE);
  BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
}

static void Afficher_Valeurs(float temp, float hum, float pres,
                             float gir, uint32_t n_anemo, uint32_t n_pluvio)
{
  char v[16];
  char txt[64];

  BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
  BSP_LCD_SetBackColor(LCD_COLOR_BLACK);

  if (lps_ok) { Format1(v, temp); snprintf(txt, sizeof(txt), "Temp (LPS22HH) : %s C", v); }
  else        { snprintf(txt, sizeof(txt), "Temp (LPS22HH) : ABSENT"); }
  Ligne(0, txt);

  if (hts_ok) { Format1(v, hum); snprintf(txt, sizeof(txt), "Humidite (HTS221): %s %%", v); }
  else        { snprintf(txt, sizeof(txt), "Humidite (HTS221): ABSENT"); }
  Ligne(1, txt);

  if (lps_ok) { Format1(v, pres); snprintf(txt, sizeof(txt), "Pression (LPS22HH): %s hPa", v); }
  else        { snprintf(txt, sizeof(txt), "Pression (LPS22HH): ABSENT"); }
  Ligne(2, txt);

  Format1(v, gir);
  snprintf(txt, sizeof(txt), "Girouette : %s deg", v);
  Ligne(3, txt);

  snprintf(txt, sizeof(txt), "Anemometre : %lu imp", (unsigned long)n_anemo);
  Ligne(4, txt);

  snprintf(txt, sizeof(txt), "Pluviometre: %lu imp", (unsigned long)n_pluvio);
  Ligne(5, txt);
}

static void Lire_Et_Afficher(void)
{
  float temp = -999.0f, hum = -999.0f, pres = -999.0f;
  float gir;
  uint32_t n_anemo, n_pluvio;

  if (lps_ok) {
    temp = LPS22HH_TemperatureRead();
    pres = LPS22HH_PressureRead();
  }
  if (hts_ok) {
    hum = HTS221_HumidityRead();
  }
  gir = ReadGirouette();

  /* Vos fonctions retournent une vitesse (km/h) et une hauteur de pluie (mm)
     et remettent le compteur à zéro. On refait le calcul à l'envers pour
     retrouver le nombre d'impulsions depuis le dernier appui :
       vitesse = n * 2.4 / 600   ->   n = vitesse * 600 / 2.4
       pluie   = n * 0.2794      ->   n = pluie / 0.2794
     Le +0.5f arrondit à l'entier le plus proche. */
  n_anemo  = (uint32_t)(ReadAnemometre() * ANEMO_FENETRE_S / ANEMO_KMH_PAR_HZ + 0.5f);
  n_pluvio = (uint32_t)(ReadPluviometre() / PLUVIO_MM_PAR_BASCULE + 0.5f);

  Afficher_Valeurs(temp, hum, pres, gir, n_anemo, n_pluvio);
}

uint8_t Test_Init(void)
{
  uint8_t ok = 1;

  /* Écran (le BSP initialise aussi la SDRAM) */
  if (BSP_LCD_Init() != LCD_OK) {
    return 0;
  }
  BSP_LCD_LayerDefaultInit(0, LCD_FB_START_ADDRESS);
  BSP_LCD_SelectLayer(0);
  BSP_LCD_Clear(LCD_COLOR_BLACK);
  BSP_LCD_SetFont(&Font20);

  /* Tactile */
  if (BSP_TS_Init(BSP_LCD_GetXSize(), BSP_LCD_GetYSize()) != TS_OK) {
    ok = 0;
  }

  /* Capteurs I2C */
  lps_ok = LPS22HH_Init();
  hts_ok = HTS221_Init();
  if (!lps_ok || !hts_ok) {
    ok = 0;
  }

  /* Compteurs matériels des capteurs SparkFun */
  HAL_TIM_Base_Start(&htim3);   /* anémomètre */
  HAL_TIM_Base_Start(&htim8);   /* pluviomètre */

  /* Écran de départ */
  BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
  BSP_LCD_SetTextColor(LCD_COLOR_YELLOW);
  BSP_LCD_DisplayStringAt(0, 5, (uint8_t *)"TEST CAPTEURS", CENTER_MODE);
  Afficher_Valeurs(-999.0f, -999.0f, -999.0f, -999.0f, 0, 0);
  Dessiner_Bouton(0);

  return ok;
}

void Test_Affichage(void)
{
  static uint32_t dernier = 0;
  static uint8_t  precedent = 0;
  TS_StateTypeDef ts;
  uint8_t dedans;

  /* Lecture du tactile toutes les 20 ms seulement */
  if ((HAL_GetTick() - dernier) < 20) {
    return;
  }
  dernier = HAL_GetTick();

  BSP_TS_GetState(&ts);
  dedans = (ts.touchDetected != 0)
        && (ts.touchX[0] >= BTN_X) && (ts.touchX[0] < (BTN_X + BTN_W))
        && (ts.touchY[0] >= BTN_Y) && (ts.touchY[0] < (BTN_Y + BTN_H));

  if (dedans != precedent) {
    Dessiner_Bouton(dedans);
  }
  if (dedans && !precedent) {      /* front montant = un appui */
    Lire_Et_Afficher();
  }
  precedent = dedans;
}
