#include "Affichage.h"
#include "main.h"
#include "stm32746g_discovery_lcd.h"
#include "CarteSD.h"
#include "HorlogeRTC.h"
#include "Image_RoseVents.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/*  Couleurs (ARGB8888)                                                */
/* ------------------------------------------------------------------ */
#define COL_FOND     0xFF101820UL
#define COL_CARTE    0xFF182839UL   /* = fond de l'image de la rose des vents */
#define COL_BORD     0xFF3A4A5E
#define COL_TEXTE    0xFFFFFFFFUL
#define COL_TEXTE2   0xFF9FB0C3UL
#define COL_BOUTON   0xFF2D4A6BUL
#define COL_VALIDER  0xFF2E7D32UL
#define COL_AIGUILLE 0xFFFF5A4FUL
#define COL_NOIR     0xFF000000UL

static const uint32_t col_mesure[NB_MES] = {
  0xFFFF9F43UL,   /* temperature */
  0xFF4FC3F7UL,   /* humidite    */
  0xFFB39DDBUL,   /* pression    */
  0xFF81C784UL,   /* vent        */
  0xFF5C9DFFUL    /* pluie       */
};
static const char *nom_mesure[NB_MES]   = {"Temperature", "Humidite", "Pression", "Vent", "Pluie"};
static const char *court_mesure[NB_MES] = {"Temp", "Hum", "Press", "Vent", "Pluie"};
static const char *unite_mesure[NB_MES] = {"C", "%", "hPa", "km/h", "mm"};
static const uint8_t dec_mesure[NB_MES] = {1, 1, 1, 1, 2};

/* ------------------------------------------------------------------ */
/*  Geometrie (ecran 480 x 272)                                        */
/* ------------------------------------------------------------------ */
/* Page 0 */
#define P0_Y_LABEL   46
#define P0_Y_PLUS    68
#define P0_Y_VAL    116
#define P0_Y_MOINS  164
#define P0_H         44
#define P0_VAL_X    140
#define P0_VAL_Y    220
#define P0_VAL_W    200
#define P0_VAL_H     44
static const uint16_t p0_x[5] = {10, 100, 190, 300, 390};
static const uint16_t p0_w[5] = {80,  80, 100,  80,  80};
static const char *p0_label[5] = {"JOUR", "MOIS", "ANNEE", "HEURE", "MIN"};

/* Page 1 */
#define P1_BTN_X    360
#define P1_BTN_Y      4
#define P1_BTN_W    116
#define P1_BTN_H     36
#define P1_CARTE_W  150
#define P1_CARTE_H  105
static const uint16_t p1_x[3] = {10, 165, 320};
static const uint16_t p1_y[2] = {48, 160};
/* cartes dans l'ordre de MesureCourbe_t : 0 temp, 1 hum, 2 pres (ligne 1) ;
   3 vent, 4 pluie (ligne 2) ; 5 = rose des vents */

/* Page 2 */
#define P2_SEL_Y      4
#define P2_SEL_W     70
#define P2_SEL_H     36
#define P2_SEL_DX    74
#define P2_SEL_X0     4
#define P2_RT_X     376
#define P2_RT_W     100
#define PLOT_X       56
#define PLOT_Y       68
#define PLOT_W      414
#define PLOT_H      164

/* ------------------------------------------------------------------ */
/*  Etat                                                               */
/* ------------------------------------------------------------------ */
static uint8_t page_affichee = 255;
static Serie_t series[NB_MES];

/* ------------------------------------------------------------------ */
/*  Outils de dessin                                                   */
/* ------------------------------------------------------------------ */
static void Texte(uint16_t x, uint16_t y, const char *s, sFONT *f, uint32_t fg, uint32_t bg)
{
  BSP_LCD_SetFont(f);
  BSP_LCD_SetTextColor(fg);
  BSP_LCD_SetBackColor(bg);
  BSP_LCD_DisplayStringAt(x, y, (uint8_t *)s, LEFT_MODE);
}

static void Texte_Centre(uint16_t x, uint16_t y, uint16_t w, const char *s,
                         sFONT *f, uint32_t fg, uint32_t bg)
{
  uint16_t lw = (uint16_t)(strlen(s) * f->Width);
  Texte((uint16_t)(x + ((w > lw) ? (w - lw) / 2 : 0)), y, s, f, fg, bg);
}

static void Rect_Plein(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t col)
{
  BSP_LCD_SetTextColor(col);
  BSP_LCD_FillRect(x, y, w, h);
}

static void Cadre(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
  BSP_LCD_SetTextColor(COL_BORD);
  BSP_LCD_DrawRect(x, y, w, h);
}

static void Bouton(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const char *s,
                   sFONT *f, uint32_t fond, uint32_t texte)
{
  Rect_Plein(x, y, w, h, fond);
  Cadre(x, y, w, h);
  Texte_Centre(x, (uint16_t)(y + (h - f->Height) / 2), w, s, f, texte, fond);
}

/* Nombre avec "dec" decimales ; "--" si la mesure est absente (-999) */
static void Formater(char *out, float v, uint8_t dec)
{
  static const uint32_t puiss[4] = {1, 10, 100, 1000};
  uint32_t x;
  const char *signe = "";

  if (v <= -998.0f) {
    strcpy(out, "--");
    return;
  }
  if (v < 0.0f) {
    signe = "-";
    v = -v;
  }
  x = (uint32_t)(v * (float)puiss[dec] + 0.5f);
  if (dec == 0) {
    sprintf(out, "%s%lu", signe, (unsigned long)x);
  } else {
    sprintf(out, "%s%lu.%0*lu", signe, (unsigned long)(x / puiss[dec]),
            (int)dec, (unsigned long)(x % puiss[dec]));
  }
}

/* ------------------------------------------------------------------ */
/*  Page 0 : mise a l'heure                                            */
/* ------------------------------------------------------------------ */
static void Page0_Fond(void)
{
  uint8_t i;

  BSP_LCD_Clear(COL_FOND);
  Texte_Centre(0, 8, 480, "MISE A L'HEURE", &Font24, COL_TEXTE, COL_FOND);
  for (i = 0; i < 5; i++) {
    Texte_Centre(p0_x[i], P0_Y_LABEL, p0_w[i], p0_label[i], &Font16, COL_TEXTE2, COL_FOND);
    Bouton(p0_x[i], P0_Y_PLUS,  p0_w[i], P0_H, "+", &Font24, COL_BOUTON, COL_TEXTE);
    Bouton(p0_x[i], P0_Y_MOINS, p0_w[i], P0_H, "-", &Font24, COL_BOUTON, COL_TEXTE);
  }
  Bouton(P0_VAL_X, P0_VAL_Y, P0_VAL_W, P0_VAL_H, "VALIDER", &Font24, COL_VALIDER, COL_TEXTE);
}

static void Page0_Valeurs(const DateHeure_t *r)
{
  char s[8];
  uint8_t i;
  unsigned v[5];

  v[0] = r->jour;  v[1] = r->mois;  v[2] = r->annee;  v[3] = r->heure;  v[4] = r->minute;
  for (i = 0; i < 5; i++) {
    if (i == 2) {
      sprintf(s, "%04u", v[i]);
    } else {
      sprintf(s, "%02u", v[i]);
    }
    Rect_Plein(p0_x[i], P0_Y_VAL, p0_w[i], P0_H, COL_CARTE);
    Cadre(p0_x[i], P0_Y_VAL, p0_w[i], P0_H);
    Texte_Centre(p0_x[i], (uint16_t)(P0_Y_VAL + (P0_H - Font24.Height) / 2), p0_w[i],
                 s, &Font24, COL_TEXTE, COL_CARTE);
  }
}

/* ------------------------------------------------------------------ */
/*  Page 1 : valeurs en temps reel                                     */
/* ------------------------------------------------------------------ */
static void Carte_Position(uint8_t k, uint16_t *x, uint16_t *y)
{
  *x = p1_x[k % 3];
  *y = p1_y[k / 3];
}

static void Page1_Fond(void)
{
  uint8_t k;
  uint16_t x, y;

  BSP_LCD_Clear(COL_FOND);
  Bouton(P1_BTN_X, P1_BTN_Y, P1_BTN_W, P1_BTN_H, "COURBES", &Font16, COL_BOUTON, COL_TEXTE);

  for (k = 0; k < 6; k++) {
    Carte_Position(k, &x, &y);
    Rect_Plein(x, y, P1_CARTE_W, P1_CARTE_H, COL_CARTE);
    Cadre(x, y, P1_CARTE_W, P1_CARTE_H);
    if (k < 5) {
      Texte((uint16_t)(x + 8), (uint16_t)(y + 6), nom_mesure[k], &Font16,
            col_mesure[k], COL_CARTE);
    }
  }
}

static void Page1_Aiguille(float dir)
{
  uint16_t x, y;
  int16_t cx, cy;
  float a, dx, dy, px, py;
  Point pts[4];

  Carte_Position(5, &x, &y);
  BSP_LCD_DrawBitmap((uint32_t)(x + 25), (uint32_t)(y + 3), (uint8_t *)RoseVents);
  cx = (int16_t)(x + 25 + ROSE_LARGEUR / 2);
  cy = (int16_t)(y + 3 + ROSE_HAUTEUR / 2);

  if (dir <= -998.0f) {
    Texte_Centre((uint16_t)(cx - 20), (uint16_t)(cy - 12), 40, "--", &Font24, COL_TEXTE, COL_CARTE);
    return;
  }
  a  = dir * 3.14159265f / 180.0f;
  dx = sinf(a);
  dy = -cosf(a);
  px = cosf(a);
  py = sinf(a);
  pts[0].X = (int16_t)(cx + 36.0f * dx + 0.5f);  pts[0].Y = (int16_t)(cy + 36.0f * dy + 0.5f);
  pts[1].X = (int16_t)(cx + 5.0f * px + 0.5f);   pts[1].Y = (int16_t)(cy + 5.0f * py + 0.5f);
  pts[2].X = (int16_t)(cx - 14.0f * dx + 0.5f);  pts[2].Y = (int16_t)(cy - 14.0f * dy + 0.5f);
  pts[3].X = (int16_t)(cx - 5.0f * px + 0.5f);   pts[3].Y = (int16_t)(cy - 5.0f * py + 0.5f);
  BSP_LCD_SetTextColor(COL_AIGUILLE);
  BSP_LCD_FillPolygon(pts, 4);
  BSP_LCD_SetTextColor(COL_TEXTE);
  BSP_LCD_FillCircle((uint16_t)cx, (uint16_t)cy, 4);
}

static void Page1_Valeurs(const Mesures_t *m)
{
  char s[32];
  uint16_t x, y;
  uint8_t k;
  DateHeure_t dh;
  float val[5];

  /* date et heure de la RTC */
  ReadRTC(&dh);
  sprintf(s, "%02u/%02u/%04u  %02u:%02u", dh.jour, dh.mois, dh.annee, dh.heure, dh.minute);
  Rect_Plein(0, 0, 350, 44, COL_FOND);
  Texte(10, 12, s, &Font20, COL_TEXTE, COL_FOND);

  val[0] = m->temp;  val[1] = m->hum;  val[2] = m->pres;  val[3] = m->vent;  val[4] = m->pluie;
  for (k = 0; k < 5; k++) {
    Carte_Position(k, &x, &y);
    Rect_Plein((uint16_t)(x + 2), (uint16_t)(y + 30), P1_CARTE_W - 4, P1_CARTE_H - 32, COL_CARTE);
    Formater(s, val[k], dec_mesure[k]);
    Texte_Centre(x, (uint16_t)(y + 44), P1_CARTE_W, s, &Font24, COL_TEXTE, COL_CARTE);
    Texte_Centre(x, (uint16_t)(y + 78), P1_CARTE_W, unite_mesure[k],
                 &Font16, COL_TEXTE2, COL_CARTE);
  }
  Page1_Aiguille(m->dir);
}

/* ------------------------------------------------------------------ */
/*  Page 2 : courbes                                                   */
/* ------------------------------------------------------------------ */
static void Page2_Boutons(MesureCourbe_t sel)
{
  uint8_t i;
  uint16_t x;

  for (i = 0; i < NB_MES; i++) {
    x = (uint16_t)(P2_SEL_X0 + P2_SEL_DX * i);
    if (i == (uint8_t)sel) {
      Bouton(x, P2_SEL_Y, P2_SEL_W, P2_SEL_H, court_mesure[i], &Font16, col_mesure[i], COL_NOIR);
    } else {
      Bouton(x, P2_SEL_Y, P2_SEL_W, P2_SEL_H, court_mesure[i], &Font16, COL_BOUTON, COL_TEXTE);
    }
  }
  Bouton(P2_RT_X, P2_SEL_Y, P2_RT_W, P2_SEL_H, "Temps reel", &Font12, COL_BOUTON, COL_TEXTE);
}

static void Page2_Courbe(MesureCourbe_t sel)
{
  const Serie_t *s = &series[sel];
  char txt[40];
  char a[12];
  uint16_t i;
  float vmin, vmax, marge;
  DateHeure_t dh;
  int16_t tot;
  int16_t x0, y0, x1, y1;
  uint16_t hh, mm;

  Rect_Plein(0, 44, 480, 228, COL_FOND);

  /* titre */
  sprintf(txt, "%s (%s) - 2 dernieres heures", nom_mesure[sel], unite_mesure[sel]);
  Texte(PLOT_X, 46, txt, &Font16, col_mesure[sel], COL_FOND);

  /* zone de trace */
  Rect_Plein(PLOT_X, PLOT_Y, PLOT_W, PLOT_H, COL_CARTE);
  Cadre(PLOT_X, PLOT_Y, PLOT_W, PLOT_H);
  BSP_LCD_SetTextColor(COL_BORD);
  BSP_LCD_DrawLine(PLOT_X, PLOT_Y + PLOT_H / 2, PLOT_X + PLOT_W - 1, PLOT_Y + PLOT_H / 2);
  BSP_LCD_DrawLine(PLOT_X + PLOT_W / 2, PLOT_Y, PLOT_X + PLOT_W / 2, PLOT_Y + PLOT_H - 1);

  /* graduations de l'axe du temps (heures de la RTC) */
  ReadRTC(&dh);
  tot = (int16_t)(dh.heure * 60 + dh.minute);
  for (i = 0; i < 3; i++) {
    int16_t t = (int16_t)((tot - 120 + 60 * i + 1440) % 1440);
    hh = (uint16_t)(t / 60);
    mm = (uint16_t)(t % 60);
    sprintf(a, "%02u:%02u", hh, mm);
    Texte((uint16_t)(PLOT_X + (PLOT_W * i) / 2 - (i == 2 ? 35 : (i == 1 ? 17 : 0))),
          (uint16_t)(PLOT_Y + PLOT_H + 6), a, &Font12, COL_TEXTE2, COL_FOND);
  }

  if (!sd_ok) {
    Texte_Centre(PLOT_X, PLOT_Y + PLOT_H / 2 - 10, PLOT_W, "Carte SD absente",
                 &Font20, COL_TEXTE, COL_CARTE);
    return;
  }
  if (s->n == 0) {
    Texte_Centre(PLOT_X, PLOT_Y + PLOT_H / 2 - 10, PLOT_W, "Pas de donnees",
                 &Font20, COL_TEXTE2, COL_CARTE);
    return;
  }

  /* echelle verticale automatique */
  vmin = vmax = s->v[0];
  for (i = 1; i < s->n; i++) {
    if (s->v[i] < vmin) vmin = s->v[i];
    if (s->v[i] > vmax) vmax = s->v[i];
  }
  if (sel == MES_PLUIE) {
    vmin = 0.0f;
    if (vmax < 0.5f) vmax = 0.5f;
  }
  if ((vmax - vmin) < 0.2f) {
    vmin -= 0.5f;
    vmax += 0.5f;
  }
  marge = (vmax - vmin) * 0.1f;
  vmax += marge;
  if (sel != MES_PLUIE) {
    vmin -= marge;
  }

  /* graduations de l'axe des valeurs */
  Formater(a, vmax, dec_mesure[sel]);
  Texte(2, PLOT_Y, a, &Font12, COL_TEXTE2, COL_FOND);
  Formater(a, (vmax + vmin) / 2.0f, dec_mesure[sel]);
  Texte(2, PLOT_Y + PLOT_H / 2 - 6, a, &Font12, COL_TEXTE2, COL_FOND);
  Formater(a, vmin, dec_mesure[sel]);
  Texte(2, PLOT_Y + PLOT_H - 12, a, &Font12, COL_TEXTE2, COL_FOND);

  /* trace */
  BSP_LCD_SetTextColor(col_mesure[sel]);
  x0 = y0 = 0;
  for (i = 0; i < s->n; i++) {
    x1 = (int16_t)(PLOT_X + 1 + ((uint32_t)s->t[i] * (PLOT_W - 3)) / FENETRE_S);
    y1 = (int16_t)(PLOT_Y + PLOT_H - 2 - (int16_t)(((s->v[i] - vmin) / (vmax - vmin)) * (PLOT_H - 3)));
    if (y1 < PLOT_Y + 1) y1 = PLOT_Y + 1;
    if (y1 > PLOT_Y + PLOT_H - 2) y1 = PLOT_Y + PLOT_H - 2;
    if (i > 0) {
      BSP_LCD_DrawLine((uint16_t)x0, (uint16_t)y0, (uint16_t)x1, (uint16_t)y1);
    }
    if (s->n <= 130) {
      BSP_LCD_FillRect((uint16_t)(x1 - 1), (uint16_t)(y1 - 1), 3, 3);
    }
    x0 = x1;
    y0 = y1;
  }
}

/* ------------------------------------------------------------------ */
/*  Fonctions publiques                                                */
/* ------------------------------------------------------------------ */
uint8_t InitAffichage(void)
{
  if (BSP_LCD_Init() != LCD_OK) {
    return 0;
  }
  BSP_LCD_LayerDefaultInit(0, LCD_FB_START_ADDRESS);
  BSP_LCD_SelectLayer(0);
  BSP_LCD_Clear(COL_FOND);
  page_affichee = 255;
  return 1;
}

void RefreshAffichage(uint8_t page, MesureCourbe_t mesure_courbe,
                      const Mesures_t *valeurs, const DateHeure_t *reglage)
{
  uint8_t change = (page != page_affichee) ? 1 : 0;

  switch (page) {
    case PAGE_REGLAGE:
      if (change) Page0_Fond();
      Page0_Valeurs(reglage);
      break;

    case PAGE_TEMPS_REEL:
      if (change) Page1_Fond();
      Page1_Valeurs(valeurs);
      break;

    case PAGE_COURBES:
      if (change) {
        ReadSD(series);          /* lecture de la carte a l'entree sur la page */
        BSP_LCD_Clear(COL_FOND);
      }
      Page2_Boutons(mesure_courbe);
      Page2_Courbe(mesure_courbe);
      break;

    default:
      return;
  }
  page_affichee = page;
}

void Ecran(EtatIHM_t *ihm, const Mesures_t *valeurs)
{
  if (ihm->changement != 1) {
    return;
  }
  RefreshAffichage(ihm->page, ihm->mesure_courbe, valeurs, &ihm->reglage);
  ihm->changement = 0;
}

const Zone_t *Affichage_Zones(uint8_t page, uint8_t *nb)
{
  static Zone_t z[11];
  uint8_t n = 0;
  uint8_t i;

  switch (page) {
    case PAGE_REGLAGE:
      for (i = 0; i < 5; i++) {
        z[n].id = (Bouton_t)(BTN_JOUR_PLUS + 2 * i);  z[n].x = p0_x[i]; z[n].y = P0_Y_PLUS;  z[n].w = p0_w[i]; z[n].h = P0_H; n++;
        z[n].id = (Bouton_t)(BTN_JOUR_MOINS + 2 * i); z[n].x = p0_x[i]; z[n].y = P0_Y_MOINS; z[n].w = p0_w[i]; z[n].h = P0_H; n++;
      }
      z[n].id = BTN_VALIDER; z[n].x = P0_VAL_X; z[n].y = P0_VAL_Y; z[n].w = P0_VAL_W; z[n].h = P0_VAL_H; n++;
      break;

    case PAGE_TEMPS_REEL:
      z[n].id = BTN_COURBES; z[n].x = P1_BTN_X; z[n].y = P1_BTN_Y; z[n].w = P1_BTN_W; z[n].h = P1_BTN_H; n++;
      break;

    case PAGE_COURBES:
      for (i = 0; i < NB_MES; i++) {
        z[n].id = (Bouton_t)(BTN_MES_TEMP + i); z[n].x = (uint16_t)(P2_SEL_X0 + P2_SEL_DX * i);
        z[n].y = P2_SEL_Y; z[n].w = P2_SEL_W; z[n].h = P2_SEL_H; n++;
      }
      z[n].id = BTN_TEMPS_REEL; z[n].x = P2_RT_X; z[n].y = P2_SEL_Y; z[n].w = P2_RT_W; z[n].h = P2_SEL_H; n++;
      break;

    default:
      break;
  }
  *nb = n;
  return z;
}
