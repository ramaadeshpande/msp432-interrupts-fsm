/*
 * Joystick.h
 *
 *  Created on: Apr 30, 2026
 *      Author: 24rd0
 */

#ifndef HAL_JOYSTICK_H_
#define HAL_JOYSTICK_H_

#include <ti/devices/msp432p4xx/driverlib/driverlib.h>
#include "HAL/Button.h"

struct _Joystick {

};
typedef struct _Joystick Joystick;


/** Constructs a new Joystick object, given a valid port and pin. */
Joystick Joystick_construct();

/** Given a button, determines if the switch is currently pushed down */
bool Button_isPressed(buttons_t* buttons_t);

/** Refreshes this Joystick so the Joystick FSM now has new outputs to interpret */
void Joystick_refresh(Joystick* Joystick);

#endif /* HAL_JOYSTICK_H_ */
