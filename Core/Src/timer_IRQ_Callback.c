/*
 * timer_IRQ_Callback.c
 *
 *  Created on: Dec 16, 2026
 *      Author: mathis
 */


#include "main.h"
#include "stm32f746xx.h"
#include "tim.h"

extern volatile uint8_t flag_timer5;
extern volatile uint8_t flag_timer2;
extern volatile uint8_t flag_timer7;
extern volatile uint8_t flag_timer6;



void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	//Code à executer si l'interruption vient du timer6
	if (htim==&htim5){
		//Activation du flag du Timer Toggle LED
		flag_timer5=1;
	}
	//Code à executer si l'interruption vient du timer 7 et que la LED du learn est activé
	else if (htim==&htim2){
		//Activation du flag Timer Measure
		flag_timer2=1;
	}
	else if (htim==&htim7){
		//Activation du flag Timer Measure
		flag_timer7=1;
	}
	else if (htim==&htim6){
		//Activation du flag Timer Measure
		flag_timer6=1;
		}

}
