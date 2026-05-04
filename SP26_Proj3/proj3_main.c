/* TI includes */
#include <LcdDriver/Crystalfontz128x128_ST7735.h>
#include <ti/devices/msp432p4xx/driverlib/driverlib.h>
#include <ti/grlib/grlib.h>

/* Standard includes */
#include <stdio.h>

/* HAL includes */
#include "HAL/Button.h"
#include "HAL/LED.h"
#include "HAL/Timer.h"
/* HAL and Application includes */
#include <HAL/UART.h>
#include <HAL/HAL.h>

#define ONE_SEC_COUNT 48000000
uint32_t timePassed = 0; //time since starting HWtimer

void initialize();

void initGraphics(Graphics_Context *g_sContext_p);
void main_loop(Graphics_Context *g_sContext_p);
void sleep();

extern void GPIO_clearInterruptFlag(uint_fast8_t selectedPort, uint_fast16_t selectedPins);
extern void UART_clearInterruptFlag(uint_fast8_t selectedPort, uint_fast16_t selectedPins);

extern void Timer32_clearInterruptFlag(uint32_t timer);
extern void T32_INT2_IRQHandler();

//timer expires, irq runs, timerexpired=true, main will check iftimerepired=true and if so, timepassed++
//uart detects input, runs handler, sets flag to true, char is saved in main


extern void Timer32_startTimer(uint32_t timer, bool oneShot);
extern uint32_t Timer32_getValue(uint32_t timer);

// A boolean variable that is true when Timer32 is expired
extern volatile bool TimerExpiredFlag;
extern volatile bool uartModified;

static UART uart;
extern char enteredChar;

//FSM for starting screens
enum GameState{
    TITLE_SCREEN,
    MENU_SCREEN,
    BUTTON_SCREEN,
    TIMER_SCREEN,
    UART_SCREEN,
    INSTRUCTIONS_SCREEN

};
typedef enum GameState GameState;
GameState state = MENU_SCREEN;  // Determines which screen is currently shown





int main(void)
{
    // Stop Watchdog Timer - THIS SHOULD ALWAYS BE THE FIRST LINE OF YOUR MAIN
    //WDT_A_holdTimer();

    initialize();

    /* Graphics context. Works in the same as it did in the previous projects.
     You may choose to make a HAL struct and store the Graphics context in there
     instead. You may also choose to use the GFX struct from Guess the Color. */
    Graphics_Context g_sContext;
    initGraphics(&g_sContext);

    //ideally start with title screen for 2 sec
    drawMenuScreen(&g_sContext);

    while (1)
    {

        sleep();

        buttons_t buttons = updateButtons(); //update button states
        switch (state)
            {

            case MENU_SCREEN:

                drawMenuScreen(&g_sContext);
                if (buttons.BB1tapped)
                {
                    state = BUTTON_SCREEN;
                }
                if (buttons.BB2tapped)
                {
                    state = INSTRUCTIONS_SCREEN;
                }
                break;
            case BUTTON_SCREEN:
                Graphics_clearDisplay(&g_sContext);
                drawButtonScreen(&g_sContext);

                if (buttons.LB2tapped)
                {
                    state = TIMER_SCREEN;
                    //restart timer at 0 when screen starts
                    timePassed = 0; //time since starting HWtimer (maybe start at -1 for final submission)
                }
                break;

            case TIMER_SCREEN:
                Graphics_clearDisplay(&g_sContext);
                drawTimerScreen(&g_sContext);

                if (buttons.LB2tapped)
                {
                    state = UART_SCREEN;
                }
                break;

            case UART_SCREEN:
                Graphics_clearDisplay(&g_sContext);
                drawUartScreen(&g_sContext);
                break;

            case INSTRUCTIONS_SCREEN:
                Graphics_clearDisplay(&g_sContext);
                drawInstructionsScreen(&g_sContext);
                if (buttons.BB2tapped)
                {
                    state = MENU_SCREEN;
                }
     default:
        break;
            }
        if (buttons.LB1tapped) {
            TurnOff_LL1();
            TurnOff_BLR();
            TurnOff_BLG();
            TurnOff_BLB();
            TurnOn_LL1();
                }
        if (buttons.BB1tapped)
        {
            TurnOff_LL1();
            TurnOff_BLR();
            TurnOff_BLG();
            TurnOff_BLB();
            TurnOn_BLR();

        }
        if (buttons.BB2tapped)
        {
            TurnOff_LL1();
            TurnOff_BLR();
            TurnOff_BLG();
            TurnOff_BLB();
            TurnOn_BLG();

        }
        if (buttons.JSBtapped)
        {
            TurnOff_LL1();
            TurnOff_BLR();
            TurnOff_BLG();
            TurnOff_BLB();
            TurnOn_BLB();
        }








        if (TimerExpiredFlag == true)
        {
            timePassed++;
            //reset expired flag
            TimerExpiredFlag = false;

        }


    }

}

void sleep()
{
    // The Launchpad Green LED is used to signify the processor is in low-power
    // mode. From the human perspective, it should seem the processor is always
    // asleep except for fractions of second here and there.

    TurnOn_LLG();
    // Enters the Low Power Mode 0 - the processor is asleep and only responds to
    // interrupts
    PCM_gotoLPM0();
    TurnOff_LLG();
}

void main_loop(Graphics_Context *g_sContext_p)
{
    buttons_t buttons = updateButtons();

    if (buttons.LB1tapped)
        Toggle_LL1();
}

// Initialization part is always device dependent and therefore does not change
// much with HAL
void initialize()
{
    // Stop watchdog timer
    WDT_A_hold(WDT_A_BASE);
    InitSystemTiming();

    initLEDs();
    initButtons();

    // add any other initializations here
    initTimer();
    initUart();


}

void initGraphics(Graphics_Context *g_sContext_p)
{
    // initializing the display
    Crystalfontz128x128_Init();
    Crystalfontz128x128_SetOrientation(LCD_ORIENTATION_UP);

    // setting up the graphics
    Graphics_initContext(g_sContext_p, &g_sCrystalfontz128x128,
                         &g_sCrystalfontz128x128_funcs);
    Graphics_setFont(g_sContext_p, &g_sFontFixed6x8);

    // set colors
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_setBackgroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);

    // apply changes by clearing background
    Graphics_clearDisplay(g_sContext_p);
}

void initLB1() {
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin1 of Port 1 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor (GPIO_PORT_P1, GPIO_PIN1);

    GPIO_clearInterruptFlag(GPIO_PORT_P1,
                            GPIO_PIN1);

    // enable interrupt on port 1, pin 1
    GPIO_enableInterrupt(GPIO_PORT_P1,
                         GPIO_PIN1);

    // the interrupt is triggered on high to low transition (tapping)
    GPIO_interruptEdgeSelect(GPIO_PORT_P1,
                             GPIO_PIN1,
                             GPIO_HIGH_TO_LOW_TRANSITION);

    // enable the port 1 interrupt
    Interrupt_enableInterrupt(INT_PORT1);

}

void initLB2() {
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin1 of Port 1 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor (GPIO_PORT_P1, GPIO_PIN4);

    GPIO_clearInterruptFlag(GPIO_PORT_P1,
                            GPIO_PIN4);

    // enable interrupt on port 1, pin 1
    GPIO_enableInterrupt(GPIO_PORT_P1,
                         GPIO_PIN4);

    // the interrupt is triggered on high to low transition (tapping)
    GPIO_interruptEdgeSelect(GPIO_PORT_P1,
                             GPIO_PIN4,
                             GPIO_HIGH_TO_LOW_TRANSITION);

    // enable the port 1 interrupt
    Interrupt_enableInterrupt(INT_PORT1);

}

void initBB1() {
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin 1 of Port 5 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor (GPIO_PORT_P5, GPIO_PIN1);

    GPIO_clearInterruptFlag(GPIO_PORT_P5,
                            GPIO_PIN1);

    // enable interrupt on port 5, pin 1
    GPIO_enableInterrupt(GPIO_PORT_P5,
                         GPIO_PIN1);

    // the interrupt is triggered on high to low transition (tapping)
    GPIO_interruptEdgeSelect(GPIO_PORT_P5,
                             GPIO_PIN1,
                             GPIO_HIGH_TO_LOW_TRANSITION);

    // enable the port 1 interrupt
    Interrupt_enableInterrupt(INT_PORT5);

}

void initBB2() {
    // Initializing S2 (switch 2 or button 2),
    // which is on Pin5 of Port 3 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor (GPIO_PORT_P3, GPIO_PIN5);

    GPIO_clearInterruptFlag(GPIO_PORT_P3,
                            GPIO_PIN5);

    // enable interrupt on port 1, pin 1
    GPIO_enableInterrupt(GPIO_PORT_P3,
                         GPIO_PIN5);

    // the interrupt is triggered on high to low transition (tapping)
    GPIO_interruptEdgeSelect(GPIO_PORT_P3,
                             GPIO_PIN5,
                             GPIO_HIGH_TO_LOW_TRANSITION);

    // enable the port 1 interrupt
    Interrupt_enableInterrupt(INT_PORT3);

}

void initJSB() {
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin 1 of Port 4 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor (GPIO_PORT_P4, GPIO_PIN1);

    GPIO_clearInterruptFlag(GPIO_PORT_P4,
                            GPIO_PIN1);

    // enable interrupt on port 5, pin 1
    GPIO_enableInterrupt(GPIO_PORT_P4,
                         GPIO_PIN1);

    // the interrupt is triggered on high to low transition (tapping)
    GPIO_interruptEdgeSelect(GPIO_PORT_P4,
                             GPIO_PIN1,
                             GPIO_HIGH_TO_LOW_TRANSITION);

    // enable the port 1 interrupt
    Interrupt_enableInterrupt(INT_PORT4);

}

void initTimer()
{
    // Initialize the timers needed for debouncing
    Timer32_initModule(TIMER32_1_BASE, // There are two timers, we are using the one with the index 0
                       TIMER32_PRESCALER_1, // The prescaler value is 1; The clock is not divided before feeding the counter
                       TIMER32_32BIT, // The counter is used in 32-bit mode; the alternative is 16-bit mode
                       TIMER32_PERIODIC_MODE); //This options is irrelevant for a one-shot timer

    // register the TimerExpired() function as the ISR for Timer32_0
    Timer32_registerInterrupt(INT_T32_INT2, T32_INT2_IRQHandler);

    Timer32_clearInterruptFlag(TIMER32_1_BASE);
    Timer32_enableInterrupt(TIMER32_1_BASE);
    Interrupt_enableInterrupt(INT_T32_INT2);

    //start timer
    // since the timer is in one-shot mode, restart it to get periodic behavior
    Timer32_setCount(TIMER32_1_BASE, ONE_SEC_COUNT);
    Timer32_startTimer(TIMER32_1_BASE, false);

}
void initUart()
{
    uart = UART_construct(USB_UART_INSTANCE, USB_UART_PORT, USB_UART_PINS); //from uart.h define statements
    UART_SetBaud_Enable(&uart, BAUD_9600);
    UART_clearInterruptFlag(EUSCI_A0_BASE, EUSCI_A_UART_RECEIVE_INTERRUPT_FLAG);
    UART_enableInterrupt(EUSCI_A0_BASE, EUSCI_A_UART_RECEIVE_INTERRUPT_FLAG);
    Interrupt_enableInterrupt(INT_EUSCIA0);
}

/**
 * Clears the entire screen to make room for the next screen in the FSM.
 *
 *
 * @return none
 */
void eraseScreen(Graphics_Context *g_sContext_p)
{
    Graphics_Rectangle R;
    R.xMin = 0;
    R.xMax = 128;
    R.yMin = 0;
    R.yMax = 128;
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
    Graphics_fillRectangle(g_sContext_p, &R);
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
}
void drawMenuScreen(Graphics_Context *g_sContext_p)
{



    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3", -1, 15, 10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "-----------", -1, 15, 25,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "BB1: Start", -1, 15, 40, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "BB2: Instructions", -1, 15, 53, true);


}
void drawButtonScreen(Graphics_Context *g_sContext_p)
{


    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - Buttons", -1, 0, 10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Press various buttons", -1, 0, 25,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "to toggle different", -1, 0, 40, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "LEDs", -1, 0, 53, true);


}
void drawTimerScreen(Graphics_Context *g_sContext_p)
{

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - HW Timer", -1, 0, 10, true);
    //Graphics_drawString(g_sContext_p, (int8_t*) "Press various buttons", -1, 0, 25,
                        //true);

    char timePassedStr[10];
    sprintf(timePassedStr, "%d", timePassed);

    Graphics_drawString(g_sContext_p, (int8_t*) "Timer Count", -1, 0, 40, true);
    Graphics_drawString(g_sContext_p, (int8_t*) timePassedStr, -1, 75, 40, true);

}

void drawUartScreen(Graphics_Context *g_sContext_p)
{
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - UART", -1, 0, 10, true);
    //Graphics_drawString(g_sContext_p, (int8_t*) "Press various buttons", -1, 0, 25,
                        //true);


    Graphics_drawString(g_sContext_p, (int8_t*) "Typed Char:", -1, 0, 100, true);

    //might need to change logic for bigger chars??
    //could use sprintf??
    char enteredCharStr[2];
    enteredCharStr[0] = enteredChar;
    enteredCharStr[1] = '\0';
    Graphics_drawString(g_sContext_p, (int8_t*) enteredCharStr, -1, 75, 100, true);


}
void drawInstructionsScreen(Graphics_Context *g_sContext_p)
{
    Graphics_drawString(g_sContext_p, (int8_t*) "Instructions", -1, 0, 10, true);

}

