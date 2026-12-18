#include "HorlogeRTC.h"
#include "main.h"
#include "rtc.h"          /* hrtc genere par CubeMX */

static uint8_t Jours_Du_Mois(uint16_t annee, uint8_t mois)
{
  static const uint8_t jours[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  uint8_t j = jours[mois - 1];
  if (mois == 2 && (annee % 4) == 0) {   /* valable de 2000 a 2099 */
    j = 29;
  }
  return j;
}

/* Jour de la semaine au format HAL : lundi = 1 ... dimanche = 7 */
static uint8_t Jour_Semaine(uint16_t annee, uint8_t mois, uint8_t jour)
{
  /* nombre de jours depuis le 01/01/1970 (algorithme "days from civil") */
  int32_t y = annee;
  int32_t m = mois;
  int32_t era, yoe, doy, doe, jours;

  if (m <= 2) {
    y -= 1;
  }
  era = y / 400;
  yoe = y - era * 400;
  doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + jour - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  jours = era * 146097 + doe - 719468;

  /* le 01/01/1970 etait un jeudi */
  return (uint8_t)(((jours + 3) % 7) + 1);
}

uint8_t UpdateRTC(const DateHeure_t *dh)
{
  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};

  if (dh->annee < 2000 || dh->annee > 2099) return 0;
  if (dh->mois < 1 || dh->mois > 12)        return 0;
  if (dh->jour < 1 || dh->jour > Jours_Du_Mois(dh->annee, dh->mois)) return 0;
  if (dh->heure > 23 || dh->minute > 59 || dh->seconde > 59)         return 0;

  sTime.Hours          = dh->heure;
  sTime.Minutes        = dh->minute;
  sTime.Seconds        = dh->seconde;
  sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
  sTime.StoreOperation = RTC_STOREOPERATION_RESET;
  if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK) return 0;

  sDate.WeekDay = Jour_Semaine(dh->annee, dh->mois, dh->jour);
  sDate.Month   = dh->mois;
  sDate.Date    = dh->jour;
  sDate.Year    = (uint8_t)(dh->annee - 2000);
  if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK) return 0;

  return 1;
}

void ReadRTC(DateHeure_t *dh)
{
  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};

  HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
  HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);   /* obligatoire apres GetTime */

  dh->annee   = (uint16_t)(2000 + sDate.Year);
  dh->mois    = sDate.Month;
  dh->jour    = sDate.Date;
  dh->heure   = sTime.Hours;
  dh->minute  = sTime.Minutes;
  dh->seconde = sTime.Seconds;
}
