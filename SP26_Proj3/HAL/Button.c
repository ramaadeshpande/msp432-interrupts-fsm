/*
 * button.c
 *
 *  Created on: Apr 6, 2021
 *      Author: leyla
 */

#include "HAL/Button.h"

#include <ti/devices/msp432p4xx/driverlib/driverlib.h>

#include "HAL/LED.h"
#include "HAL/Timer.h"

// A boolean variable that is true when a high-to-low transition is sensed on
// JSB For a global variable, the keyword static limits the scope of the
// variable to this function only. This means functions in other files of the
// project cannot access this variable
volatile static bool LB1modified;
volatile static bool LB2modified;
volatile static bool BB1modified;
volatile static bool BB2modified;
volatile static bool JSBmodified;
// 300 ms debouncing wait
#define DEBOUNCE_WAIT 300

// An internal function that initializes a button and enables the high-to-low
// transition
void initButton(uint_fast8_t selectedPort, uint_fast16_t selectedPins) {
  // This sets up an input with pull-up resistor. If the input does not need the
  // pull-up resistor, the extra added resistor is harmless.
  GPIO_setAsInputPinWithPullUpResistor(selectedPort, selectedPins);

  // clear interrupt on port selectedPort, pin selectedPins
  // If we fail to this, we "might" get an interrupt as soon we enable interrupt
  GPIO_clearInterruptFlag(selectedPort, selectedPins);

  // enable interrupt on port selectedPort, pin selectedPins
  GPIO_enableInterrupt(selectedPort, selectedPins);

  // the interrupt is triggered on high to low transition (tapping)
  GPIO_interruptEdgeSelect(selectedPort, selectedPins,
                           GPIO_HIGH_TO_LOW_TRANSITION);
}

void initButtons() {
  initButton(GPIO_PORT_P1, GPIO_PIN1);  // LB1
  initButton(GPIO_PORT_P1, GPIO_PIN4);  // LB2
  initButton(GPIO_PORT_P5, GPIO_PIN1);  // BB1
  initButton(GPIO_PORT_P3, GPIO_PIN5);  // BB2
  initButton(GPIO_PORT_P4, GPIO_PIN1);  // JSB
  Interrupt_enableInterrupt(INT_PORT1); // Enable the port 1 interrupt related to LB1
  Interrupt_enableInterrupt(INT_PORT5); // Enable the port 1 interrupt related to BB1
  Interrupt_enableInterrupt(INT_PORT3); // Enable the port 1 interrupt related to BB2
  Interrupt_enableInterrupt(INT_PORT4); // Enable the port 1 interrupt related to JSB

  LB1modified = false; // Start from a clean slate
}

void PORT1_IRQHandler() {
  // We check to see if the port5 interrupt came from BB1
    // In our case on only S1/S2 (attached to Pin1/4) can provide interrupt.
    // However, this is not true for all programs, so in general, you have to check
    // to make sure what pin created the interrupt
    if (GPIO_getInterruptStatus(GPIO_PORT_P1,
                                GPIO_PIN1))
    {
        LB1modified = true;
        // The very critical step to make sure once we leave ISR, we don't come back to ISR again.
        // This tells the GPIO, the CPU has heard the interrupt and it should clear it.
        GPIO_clearInterruptFlag(GPIO_PORT_P1,
                                GPIO_PIN1);

    }

    if (GPIO_getInterruptStatus(GPIO_PORT_P1,
                                GPIO_PIN4))
    {
        LB2modified = true;
        // The very critical step to make sure once we leave ISR, we don't come back to ISR again.
        // This tells the GPIO, the CPU has heard the interrupt and it should clear it.
        GPIO_clearInterruptFlag(GPIO_PORT_P1,
                                GPIO_PIN4);

    }
}

//for BB2
void PORT3_IRQHandler() {

    if (GPIO_getInterruptStatus(GPIO_PORT_P3,
                                GPIO_PIN5))
    {
        BB2modified = true;

    }
    // The very critical step to make sure once we leave ISR, we don't come back to ISR again.
    // This tells the GPIO, the CPU has heard the interrupt and it should clear it.
    GPIO_clearInterruptFlag(GPIO_PORT_P3,
                            GPIO_PIN5);
}


//for JSB
void PORT4_IRQHandler() {

    if (GPIO_getInterruptStatus(GPIO_PORT_P4,
                                GPIO_PIN1))
    {
        JSBmodified = true;

    }
    // The very critical step to make sure once we leave ISR, we don't come back to ISR again.
    // This tells the GPIO, the CPU has heard the interrupt and it should clear it.
    GPIO_clearInterruptFlag(GPIO_PORT_P4,
                            GPIO_PIN1);
}

//for BB1
void PORT5_IRQHandler() {

    if (GPIO_getInterruptStatus(GPIO_PORT_P5,
                                GPIO_PIN1))
    {
        BB1modified = true;

    }
    // The very critical step to make sure once we leave ISR, we don't come back to ISR again.
    // This tells the GPIO, the CPU has heard the interrupt and it should clear it.
    GPIO_clearInterruptFlag(GPIO_PORT_P5,
                            GPIO_PIN1);
}
bool LB1tapped() {
// This variable is true if we are in debouncing state (we are ignoring the
// extra transitions) This variable has to be static so that it "remembers"
  static bool debouncing = false;

// The SW timer used for debouncing. It has to be static, otherwise it won't
// work.
  static SWTimer debounceTimer;

// the single output of the FMS
  bool tapped = false;

// If we are in debouncing state and the debouncing timer is expired, in other
// words, if wait time is over, we should leave the debouncing state.
  if (debouncing && SWTimer_expired(&debounceTimer))
      {
       debouncing = false;
       LB1modified = false;
      }

// if we are not in the debouncing state and a transition is detected
  if (!debouncing && LB1modified) {
    // We are not in debouncing and the first transition is detected
    tapped = true;

    // Let's enter debouncing state
    debouncing = true;

    // We should setup a timer for how much to wait
    debounceTimer = SWTimer_construct(DEBOUNCE_WAIT);
    SWTimer_start(&debounceTimer);
  }

// This is a very critical step similar to clearing interrupt flag.
// If we don't refresh this variable, next time we enter this function, we
// think a new transition has happened.
  LB1modified = false;

  return tapped;
}

bool LB2tapped() {
// This variable is true if we are in debouncing state (we are ignoring the
// extra transitions) This variable has to be static so that it "remembers"
  static bool debouncing = false;

// The SW timer used for debouncing. It has to be static, otherwise it won't
// work.
  static SWTimer debounceTimer;

// the single output of the FMS
  bool tapped = false;

// If we are in debouncing state and the debouncing timer is expired, in other
// words, if wait time is over, we should leave the debouncing state.
  if (debouncing && SWTimer_expired(&debounceTimer))
      {
       debouncing = false;
       LB2modified = false;
      }

// if we are not in the debouncing state and a transition is detected
  if (!debouncing && LB2modified) {
    // We are not in debouncing and the first transition is detected
    tapped = true;

    // Let's enter debouncing state
    debouncing = true;

    // We should setup a timer for how much to wait
    debounceTimer = SWTimer_construct(DEBOUNCE_WAIT);
    SWTimer_start(&debounceTimer);
  }

// This is a very critical step similar to clearing interrupt flag.
// If we don't refresh this variable, next time we enter this function, we
// think a new transition has happened.
  LB2modified = false;

  return tapped;
}

bool BB1tapped() {
// This variable is true if we are in debouncing state (we are ignoring the
// extra transitions) This variable has to be static so that it "remembers"
  static bool debouncing = false;

// The SW timer used for debouncing. It has to be static, otherwise it won't
// work.
  static SWTimer debounceTimer;

// the single output of the FMS
  bool tapped = false;

// If we are in debouncing state and the debouncing timer is expired, in other
// words, if wait time is over, we should leave the debouncing state.
  if (debouncing && SWTimer_expired(&debounceTimer))
      {
       debouncing = false;
       BB1modified = false;
      }

// if we are not in the debouncing state and a transition is detected
  if (!debouncing && BB1modified) {
    // We are not in debouncing and the first transition is detected
    tapped = true;

    // Let's enter debouncing state
    debouncing = true;

    // We should setup a timer for how much to wait
    debounceTimer = SWTimer_construct(DEBOUNCE_WAIT);
    SWTimer_start(&debounceTimer);
  }

// This is a very critical step similar to clearing interrupt flag.
// If we don't refresh this variable, next time we enter this function, we
// think a new transition has happened.
  BB1modified = false;

  return tapped;
}

bool BB2tapped() {
// This variable is true if we are in debouncing state (we are ignoring the
// extra transitions) This variable has to be static so that it "remembers"
  static bool debouncing = false;

// The SW timer used for debouncing. It has to be static, otherwise it won't
// work.
  static SWTimer debounceTimer;

// the single output of the FMS
  bool tapped = false;

// If we are in debouncing state and the debouncing timer is expired, in other
// words, if wait time is over, we should leave the debouncing state.
  if (debouncing && SWTimer_expired(&debounceTimer))
      {
       debouncing = false;
       BB2modified = false;
      }

// if we are not in the debouncing state and a transition is detected
  if (!debouncing && BB2modified) {
    // We are not in debouncing and the first transition is detected
    tapped = true;

    // Let's enter debouncing state
    debouncing = true;

    // We should setup a timer for how much to wait
    debounceTimer = SWTimer_construct(DEBOUNCE_WAIT);
    SWTimer_start(&debounceTimer);
  }

// This is a very critical step similar to clearing interrupt flag.
// If we don't refresh this variable, next time we enter this function, we
// think a new transition has happened.
  BB2modified = false;

  return tapped;
}

bool JSBtapped() {
// This variable is true if we are in debouncing state (we are ignoring the
// extra transitions) This variable has to be static so that it "remembers"
  static bool debouncing = false;

// The SW timer used for debouncing. It has to be static, otherwise it won't
// work.
  static SWTimer debounceTimer;

// the single output of the FMS
  bool tapped = false;

// If we are in debouncing state and the debouncing timer is expired, in other
// words, if wait time is over, we should leave the debouncing state.
  if (debouncing && SWTimer_expired(&debounceTimer))
      {
       debouncing = false;
       JSBmodified = false;
      }

// if we are not in the debouncing state and a transition is detected
  if (!debouncing && JSBmodified) {
    // We are not in debouncing and the first transition is detected
    tapped = true;

    // Let's enter debouncing state
    debouncing = true;

    // We should setup a timer for how much to wait
    debounceTimer = SWTimer_construct(DEBOUNCE_WAIT);
    SWTimer_start(&debounceTimer);
  }

// This is a very critical step similar to clearing interrupt flag.
// If we don't refresh this variable, next time we enter this function, we
// think a new transition has happened.
  JSBmodified = false;

  return tapped;
}






// This function calls all the functions that check button status and stores
// them in one structure This will allow the user to reliably get the latest
// button status. If we choose not to use this method, the user has to be
// careful to call JSBtapped() or any similar function only once in the main
// loop.
buttons_t updateButtons() {
  buttons_t buttons;

  buttons.LB1tapped = LB1tapped();
  buttons.LB2tapped = LB2tapped();
  buttons.BB1tapped = BB1tapped();
  buttons.BB2tapped = BB2tapped();
  buttons.JSBtapped = JSBtapped();

  return (buttons);
}


