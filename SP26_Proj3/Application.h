/*
 * Application.h
 *
 *  Created on: May 7, 2026
 *      Author: 24rd0
 */


#ifndef APPLICATION_H_
#define APPLICATION_H_

#include <HAL/HAL.h>


//wait times
#define TITLE_SCREEN_WAIT 2000 //2 seconds

//FSM
//FSM for starting screens
enum GameState{
    TITLE_SCREEN,
    MENU_SCREEN,
    BUTTON_SCREEN,
    TIMER_SCREEN,
    UART_SCREEN,
    INSTRUCTIONS_SCREEN,
    JOYSTICK_SCREEN,
    COLOR_MIXER_SCREEN

};
typedef enum GameState GameState;

//FSM for cursor positions
enum CursorState{
    RED_CURSOR,
    BLUE_CURSOR,
    GREEN_CURSOR

};
typedef enum CursorState CursorState;



//copied from Application.h struct in Projects 1/2
typedef struct {
    SWTimer timer;    // General-purpose timer for when screens must disappear
    SWTimer buzzerTimer;
    bool checkBuzzer;

    uint32_t timePassed; //time since entering screen
    bool screenChange; //if screen needs to be updated

    int redVal;
    int greenVal;
    int blueVal;
    int redDutyCycleVal;
    int greenDutyCycleVal;
    int blueDutyCycleVal;

    GameState state;
    CursorState cursorState;
} Application;


#endif /* APPLICATION_H_ */
