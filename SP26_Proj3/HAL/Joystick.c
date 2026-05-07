/*
 * Joystick.c
 *
 *  Created on: Apr 30, 2026
 *      Author: 24rd0
 */

#include <HAL/Joystick.h>
#define LEFT_THRESHOLD 3000
#define RIGHT_THRESHOLD 13000
#define UP_THRESHOLD 13000
#define DOWN_THRESHOLD 3000

static volatile bool joystickModified = false;
static volatile int xCoordinate = 0;
static volatile int yCoordinate = 0;

enum _JoystickDebounceStateLeft { LEFT, NOT_LEFT };
typedef enum _JoystickDebounceStateLeft _JoystickDebounceStateLeft;

enum _JoystickDebounceStateRight { RIGHT, NOT_RIGHT };
typedef enum _JoystickDebounceStateRight _JoystickDebounceStateRight;

enum _JoystickDebounceStateUp { UP, NOT_UP };
typedef enum _JoystickDebounceStateUp _JoystickDebounceStateUp;

enum _JoystickDebounceStateDown { DOWN, NOT_DOWN };
typedef enum _JoystickDebounceStateDown _JoystickDebounceStateDown;

// Initializing the ADC which resides on SoC
void initADC() {
    ADC14_enableModule();

    ADC14_initModule(ADC_CLOCKSOURCE_SYSOSC,
                     ADC_PREDIVIDER_1,
                     ADC_DIVIDER_1,
                     0
    );

    // This configures the ADC to store output results
    // in ADC_MEM0 for joystick X.
    // Todo: if we want to add joystick Y, then, we have to use more memory locations
    ADC14_configureMultiSequenceMode(ADC_MEM0, ADC_MEM1, true);


    // This configures the ADC in manual conversion mode
    // Software will start each conversion.
    ADC14_enableSampleTimer(ADC_MANUAL_ITERATION); //changed from ADC_AUTOMATIC_ITERATION
}


void startADC() {
    // Starts the ADC with the first conversion
    // in repeat-mode, subsequent conversions run automatically
    ADC14_enableConversion();
    ADC14_toggleConversionTrigger();
}


// Interfacing the Joystick with ADC (making the proper connections in software)
void initJoyStick() {

    // This configures ADC_MEM0 to store the result from
    // input channel A15 (Joystick X), in non-differential input mode
    // (non-differential means: only a single input pin)
    // The reference for Vref- and Vref+ are VSS and VCC respectively
    ADC14_configureConversionMemory(ADC_MEM0,
                                    ADC_VREFPOS_AVCC_VREFNEG_VSS,
                                    ADC_INPUT_A15,                 // joystick X
                                    ADC_NONDIFFERENTIAL_INPUTS);

    // This selects the GPIO as analog input
    // A15 is multiplexed on GPIO port P6 pin PIN0

    GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P6,
                                               GPIO_PIN0,
                                               GPIO_TERTIARY_MODULE_FUNCTION);

    ADC14_configureConversionMemory(ADC_MEM1,
                                    ADC_VREFPOS_AVCC_VREFNEG_VSS,
                                    ADC_INPUT_A9,                 // joystick Y
                                    ADC_NONDIFFERENTIAL_INPUTS);

    GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P4,
                                               GPIO_PIN4,
                                               GPIO_TERTIARY_MODULE_FUNCTION);

}


/**
 * Constructs a Joystick
 * Initializes the output FSMs.
 *
 *
 * @return a constructed Joystick with debouncing and output FSMs initialized
 */
Joystick Joystick_construct() {
    // The Joystick object which will be returned at the end of construction
    Joystick Joystick;

    initADC();
    initJoyStick();
    startADC();

    // Initialize all buffered outputs of the Joystick
    //Joystick.pushState = RELEASED;
    //Joystick.isTapped = false;

    // Return the constructed Joystick object to the user
    return Joystick;
}

/**
 * Refreshes the input of the provided Joystick by polling its x and y channel
 *
 * @param joystick_p: The Joystick object to refresh
 */
void Joystick_refresh(Joystick* joystick_p)
{
    //resets to false
    joystick_p->isTappedToLeft = false;
    joystick_p->isTappedToRight = false;
    joystick_p->isTappedUp = false;
    joystick_p->isTappedDown = false;

    joystick_p->x = ADC14_getResult(ADC_MEM0);  //actually need for proj 3
    joystick_p->y = ADC14_getResult(ADC_MEM1);//actually need for proj 3

    static _JoystickDebounceStateLeft leftState = NOT_LEFT;
    static _JoystickDebounceStateRight rightState = NOT_RIGHT;
    static _JoystickDebounceStateUp upState = NOT_UP;
    static _JoystickDebounceStateDown downState = NOT_DOWN;
    switch(leftState)
    {
    case NOT_LEFT:
        if (joystick_p->x < LEFT_THRESHOLD)
        {
            leftState = LEFT;
            joystick_p->isTappedToLeft = true;
        }
        break;
    case LEFT:
        if (joystick_p->x > LEFT_THRESHOLD)
        {
            leftState = NOT_LEFT;
        }
        break;
    }
    switch(rightState)
    {
    case NOT_RIGHT:
        if (joystick_p->x > RIGHT_THRESHOLD)
        {
            rightState = RIGHT;
            joystick_p->isTappedToRight = true;
        }
        break;
    case RIGHT:
        if (joystick_p->x < RIGHT_THRESHOLD)
        {
            rightState = NOT_RIGHT;
        }
        break;
    }
    switch(upState)
    {
    case NOT_UP:
        if (joystick_p->y > UP_THRESHOLD)
        {
            upState = UP;
            joystick_p->isTappedUp = true;
        }
        break;
    case UP:
        if (joystick_p->y < UP_THRESHOLD)
        {
            upState = NOT_UP;
        }
    }
    switch(downState)
        {
        case NOT_DOWN:
            if (joystick_p->y > DOWN_THRESHOLD)
            {
                downState = DOWN;
                joystick_p->isTappedDown = true;
            }
            break;
        case DOWN:
            if (joystick_p->y < DOWN_THRESHOLD)
            {
                downState = NOT_DOWN;
            }
            break;
        }
}

/** Given a Joystick, determines if the joystick is currently pressed to the left */
bool Joystick_isPressedToLeft(Joystick* joystick_p)
{
    return (joystick_p->x < LEFT_THRESHOLD); //3000
}
/** Given a Joystick, determines if it was "tapped" to left - it went from the middle to the left */
bool Joystick_isTappedToLeft(Joystick* joystick_p)
{
    return joystick_p->isTappedToLeft;
}

/** Given a Joystick, determines if it was "tapped" to right - it went from the middle to the right */
bool Joystick_isTappedToRight(Joystick* joystick_p)
{
    return joystick_p->isTappedToRight;
}

bool Joystick_isTappedUp(Joystick* joystick_p)
{
    return joystick_p->isTappedUp;
}
bool Joystick_isTappedDown(Joystick* joystick_p)
{
    return joystick_p->isTappedDown;
}


void ADC14_IRQHandler()
{
    if (ADC14_getInterruptStatus() & ADC_INT1)
    {

        xCoordinate = ADC14_getResult(ADC_MEM0);  //actually need for proj 3
        yCoordinate = ADC14_getResult(ADC_MEM1);  //actually need for proj 3

        joystickModified = true;

        // The very critical step to make sure once we leave ISR, we don't come back to ISR again.
        // This tells the GPIO, the CPU has heard the interrupt and it should clear it.
        //extern void ADC14_clearInterruptFlag(uint_fast64_t mask);
        ADC14_clearInterruptFlag(ADC_INT1);


    }
}

//getter/setter functions to use in main
void setJoystickModifiedTrue()
{
    joystickModified = true;
}
int getXCoordinate()
{
    return xCoordinate;
}

int getYCoordinate()
{
    return yCoordinate;
}
void setJoystickModifiedFalse()
{
    joystickModified = false;

}
bool getJoystickModified()
{
    return joystickModified;
}



