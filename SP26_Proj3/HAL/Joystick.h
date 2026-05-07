/*
 * Joystick.h
 *
 *  Created on: Apr 30, 2026
 *      Author: 24rd0
 */

#ifndef HAL_JOYSTICK_H_
#define HAL_JOYSTICK_H_


#include <ti/devices/msp432p4xx/driverlib/driverlib.h>

struct _Joystick {
    uint_fast16_t x;
    uint_fast16_t y;

    bool isTappedToLeft;
    bool isTappedToRight;
    bool isTappedUp;
    bool isTappedDown;
};
typedef struct _Joystick Joystick;

/** Constructs a new Joystick object, given a valid port and pin. */
Joystick Joystick_construct();

/** Given a Joystick, determines if the joystick is currently pressed to the left */
bool Joystick_isPressedToLeft(Joystick* Joystick);

/** Given a Joystick, determines if it was "tapped" to left- it went from the middle to the left */
bool Joystick_isTappedToLeft(Joystick* Joystick);

bool Joystick_isTappedUp(Joystick* Joystick);

bool Joystick_isTappedDown(Joystick* Joystick);

/** Refreshes this Joystick so the Joystick FSM now has new outputs to interpret */
void Joystick_refresh(Joystick* Joystick);


#endif /* HAL_JOYSTICK_H_ */
