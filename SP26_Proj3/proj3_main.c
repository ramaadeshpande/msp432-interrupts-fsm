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
#include <Application.h>
#include <HAL/Joystick.h>

#define JOYSTICK_ARRAY_VAL 20
#define TIMER_COLORMIXER_ARRAY_VAL 10
#define UART_ARRAY_VAL 2

#define ONE_SEC_COUNT 48000000
#define JOYSTICK_SEC_COUNT 4800000
#define BUZZER_TIME_MS 1000 //1 second

//PWM stuff
#define PWM_PERIOD_CYCLES 1250
#define DUTY_CYCLE_FRACTION_BLUE 0
// The number of on cycles (Timer_A counter cycles)
#define BLUE_ON_CYCLES (DUTY_CYCLE_FRACTION_BLUE * PWM_PERIOD_CYCLES)
// The number of off cycles (Timer_A counter cycles)
#define BLUE_OFF_CYCLES ((1 - DUTY_CYCLE_FRACTION_BLUE) * PWM_PERIOD_CYCLES)
#define BLU_COMPARE_CYCLES BLUE_OFF_CYCLES
// The BLUE LED is wired to TA2.1.
// As the programmer we cannot change this. It is decided by the board designer
#define BLU_TIMER TIMER_A2_BASE
#define BLU_CHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_1
#define RED_TIMER TIMER_A0_BASE
#define RED_CHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_3
#define GREEN_TIMER TIMER_A0_BASE
#define GREEN_CHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_1  //A0 so wont conflict with blue also being register 1
#define DUTY_CYCLE_FRACTION_RED 0
#define RED_ON_CYCLES (DUTY_CYCLE_FRACTION_RED * PWM_PERIOD_CYCLES)
#define RED_OFF_CYCLES ((1 - DUTY_CYCLE_FRACTION_RED) * PWM_PERIOD_CYCLES)
#define RED_COMPARE_CYCLES RED_OFF_CYCLES
#define DUTY_CYCLE_FRACTION_GREEN 0
#define GREEN_ON_CYCLES (DUTY_CYCLE_FRACTION_GREEN * PWM_PERIOD_CYCLES)
#define GREEN_OFF_CYCLES ((1 - DUTY_CYCLE_FRACTION_GREEN) * PWM_PERIOD_CYCLES)
#define GREEN_COMPARE_CYCLES GREEN_OFF_CYCLES

//buzzer stuff
#define BUZZER_PWM_PERIOD_CYCLES 284
#define BUZZER_DUTY_CYCLE_FRACTION 0.5
#define BUZZER_ON_CYCLES (BUZZER_DUTY_CYCLE_FRACTION * BUZZER_PWM_PERIOD_CYCLES)
#define BUZZER_OFF_CYCLES ((1 - BUZZER_DUTY_CYCLE_FRACTION) * BUZZER_PWM_PERIOD_CYCLES)
#define BUZZER_COMPARE_CYCLES BUZZER_OFF_CYCLES
#define BUZZER_TIMER TIMER_A0_BASE
#define BUZZER_CHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_4

//replace hardcoded values
#define COLOR_VAL_INCREASE 17 //increase or decrease by 17
#define COLOR_VAL_MIN 17
#define COLOR_VAL_MAX 238
#define COLOR_VAL_RANGE 255


//function declarations
void initialize();
void initGraphics(Graphics_Context *g_sContext_p);
void main_loop(Graphics_Context *g_sContext_p);
void sleep();
void initLB1();
void initLB2();
void initBB1();
void initBB2();
void initJSB();
void initTimer();
void initUart();
void initJoystick();
void drawTitleScreen(Graphics_Context *g_sContext_p);
void drawMenuScreen(Graphics_Context *g_sContext_p);
void drawButtonScreen(Graphics_Context *g_sContext_p);
void drawTimerScreen(Graphics_Context *g_sContext_p, Application *app);
void updateTimerValue(Graphics_Context *g_sContext_p, Application *app);
void drawUartScreen(Graphics_Context *g_sContext_p);
void drawJoystickScreen(Graphics_Context *g_sContext_p);
void drawColorMixerScreen(Graphics_Context *g_sContext_p,
                          Application *app);
void drawInstructionsScreen(Graphics_Context *g_sContext_p);
void moveCursorDownLogic(buttons_t buttons, Application *app);
void moveCursorUpLogic(buttons_t buttons, Application *app);
void drawCursorLogic(Graphics_Context *g_sContext_p, Application *app);
void colorValLogic(buttons_t buttons, Application *app);
void initColorPWM();
void initBuzzerPWM();
void initPWMPins();
void initBuzzerPWMPins();
void resetBLED();
void playBuzzer(Application *app);
void printTerminalInstructions(UART *uart_p);

bool getJoystickModified();
void setJoystickModifiedFalse();
bool getTimerExpiredFlag();
void setTimerExpiredFlagFalse();
int getXCoordinate();
int getYCoordinate();
char getEnteredChar();
bool getUartModified();
void setUartModifiedFalse();
void resetChar();
//Extra Credit: Upload image to title screen.
extern const Graphics_Image dino8BPP_UNCOMP;

extern void HWTimerISR();


/**
 * The main constructor for your application. This function should initialize
 * each of the FSMs which implement the application logic of your project.
 *
 * @return a completely initialized Application object
 */
Application Application_construct()
{
    Application app;

    //title screen 2 second timer
    app.timer = SWTimer_construct(TITLE_SCREEN_WAIT);
    SWTimer_start(&app.timer);
    //SW timer to stop buzzer after 1 sec
    app.buzzerTimer = SWTimer_construct(BUZZER_TIME_MS);
    app.checkBuzzer = false; //default not expired

    // Initialization of FSM variables
    app.state = TITLE_SCREEN;
    app.cursorState = RED_CURSOR;

    app.timePassed = 0;
    app.screenChange = true;
    app.redVal = 0;
    app.greenVal = 0;
    app.blueVal = 0;
    app.redDutyCycleVal = 0;
    app.greenDutyCycleVal = 0;
    app.blueDutyCycleVal = 0;

    return app;
}
/**
 * Main program.
 */
int main(void)
{
    // Stop Watchdog Timer - THIS SHOULD ALWAYS BE THE FIRST LINE OF YOUR MAIN
    WDT_A_holdTimer();

    initialize();

    Application app = Application_construct();
    //contruct joystick for traversing through menu/color mixer
    Joystick joystick = Joystick_construct();
    //construct uart for printing to terminal
    UART uart = UART_construct(USB_UART_INSTANCE, USB_UART_PORT, USB_UART_PINS);


    /* Graphics context. Works in the same as it did in the previous projects.
     You may choose to make a HAL struct and store the Graphics context in there
     instead. You may also choose to use the GFX struct from Guess the Color. */
    Graphics_Context g_sContext;
    initGraphics(&g_sContext);

    drawTitleScreen(&g_sContext);

    while (1)
    {

        sleep();
        Joystick_refresh(&joystick);
        buttons_t buttons = updateButtons(); //update button states
        switch (app.state)
        {
        case TITLE_SCREEN:
            if (SWTimer_expired(&app.timer))
            {
                app.state = MENU_SCREEN;
                Graphics_clearDisplay(&g_sContext);
                app.screenChange = true;
            }
            break;

        case MENU_SCREEN:

            if (app.screenChange)
            {
                drawMenuScreen(&g_sContext);
                app.screenChange = false;
            }
            if (buttons.BB1tapped)
            {
                app.state = BUTTON_SCREEN;
                resetBLED(); //clear BLED for button screen
                TurnOff_LL1(); //turn of LL! along with BLED
                Graphics_clearDisplay(&g_sContext);
                app.screenChange = true; //change on screen that must be reflected

            }
            if (buttons.BB2tapped)
            {
                app.state = INSTRUCTIONS_SCREEN;
                Graphics_clearDisplay(&g_sContext);
                app.screenChange = true; //change on screen that must be reflected

            }
            break;
        case BUTTON_SCREEN:
            if (app.screenChange)
            {
                resetBLED(); //clear BLED for button screen
                TurnOff_LL1(); //turn of LL! along with BLED
                drawButtonScreen(&g_sContext);
                app.screenChange = false;
            }
            if (buttons.LB2tapped)
            {
                playBuzzer(&app);
                app.state = TIMER_SCREEN;
                //restart timer at 0 when screen starts
                app.timePassed = 0; //time since starting HWtimer (maybe start at -1 for final submission)
                Graphics_clearDisplay(&g_sContext);
                resetBLED(); //blank BLED for next screen
                TurnOff_LL1(); //turn off LL! along with BLED
                app.screenChange = true; //change on screen that must be reflected

            }
            break;

        case TIMER_SCREEN:
            if (app.screenChange)
            {
                drawTimerScreen(&g_sContext, &app);
                app.screenChange = false;
            }

            if (buttons.LB2tapped)
            {
                playBuzzer(&app);
                app.state = UART_SCREEN;
                printTerminalInstructions(&uart);
                Graphics_clearDisplay(&g_sContext);

                app.screenChange = true; //change on screen that must be reflected

            }
            break;

        case UART_SCREEN:
            if (app.screenChange || getUartModified())
            {
                drawUartScreen(&g_sContext);
                app.screenChange = false;
                setUartModifiedFalse();
            }
            if (buttons.LB2tapped)
            {
                resetChar(); //reset uart char value
                playBuzzer(&app);
                app.state = JOYSTICK_SCREEN;
                Graphics_clearDisplay(&g_sContext);
                ADC14_clearInterruptFlag(ADC_INT1);
                ADC14_enableInterrupt(ADC_INT1);
                Interrupt_enableInterrupt(INT_ADC14);
                app.screenChange = true; //change on screen that must be reflected

            }
            break;
        case JOYSTICK_SCREEN:
            if (app.screenChange || getJoystickModified())
            {
                drawJoystickScreen(&g_sContext);
                app.screenChange = false;
                setJoystickModifiedFalse();
            }
            if (buttons.LB2tapped)
            {
                playBuzzer(&app);
                app.state = COLOR_MIXER_SCREEN;
                //reset values on screen
                app.redVal = 0;
                app.greenVal = 0;
                app.blueVal = 0;
                app.cursorState = RED_CURSOR;

                Graphics_clearDisplay(&g_sContext);
                app.screenChange = true; //change on screen that must be reflected

            }
            break;
        case COLOR_MIXER_SCREEN:
            if (app.screenChange)
            {
                drawColorMixerScreen(&g_sContext, &app);
                //start at cursor val red
                drawCursorLogic(&g_sContext, &app);
                app.screenChange = false;

            }
            //to select color
            if (buttons.JSBtapped || Joystick_isTappedDown(&joystick)) //use JSB or joystick
            {
                moveCursorDownLogic(buttons, &app);
                drawCursorLogic(&g_sContext, &app);
            }

            if (Joystick_isTappedUp(&joystick)) //no button option because buttons should only go top to bottom
            {
                moveCursorUpLogic(buttons, &app);
                drawCursorLogic(&g_sContext, &app);
            }
            //to change color values
            if (buttons.BB1tapped || buttons.BB2tapped)
            {
                colorValLogic(buttons, &app);
                drawColorMixerScreen(&g_sContext, &app);
                drawCursorLogic(&g_sContext, &app);
            }
            if (buttons.LB2tapped)
            {
                playBuzzer(&app);
                app.state = BUTTON_SCREEN;
                Graphics_clearDisplay(&g_sContext);
                app.screenChange = true; //change on screen that must be reflected

            }

            break;

        case INSTRUCTIONS_SCREEN:
            if (app.screenChange)
            {
                drawInstructionsScreen(&g_sContext);
                app.screenChange = false;
            }
            if (buttons.BB2tapped)
            {
                app.state = MENU_SCREEN;
                Graphics_clearDisplay(&g_sContext);
                app.screenChange = true; //change on screen that must be reflected

            }
            break;

        default:
            break;
        }
        if (app.state == BUTTON_SCREEN) //run button interrupt only on button screen, and stop BLED from getting confused between button and colormixer
        {
            if (buttons.LB1tapped)
            {
                TurnOff_LL1();
                TurnOff_BLR();
                TurnOff_BLG();
                TurnOff_BLB();
                TurnOn_LL1();

                //turn off all rgb colors
                Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL, 0); //set to min red value using PWM not GPIO
                Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL, 0); //set to min green value using PWM not GPIO
                Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL, 0); //set to min blue value using PWM not GPIO

            }
            if (buttons.BB1tapped)
            {
                TurnOff_LL1();
                TurnOff_BLR();
                TurnOff_BLG();
                TurnOff_BLB();
                TurnOn_BLR();
                Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL,
                PWM_PERIOD_CYCLES); //set to max red value using PWM not GPIO
                //set other rbg colors to 0
                Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL, 0); //set to min green value using PWM not GPIO
                Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL, 0); //set to min blue value using PWM not GPIO

            }
            if (buttons.BB2tapped)
            {
                TurnOff_LL1();
                TurnOff_BLR();
                TurnOff_BLG();
                TurnOff_BLB();
                TurnOn_BLG();
                Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL,
                PWM_PERIOD_CYCLES); //set to max green value using PWM not GPIO
                //set other rbg colors to 0
                Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL, 0); //set to min red value using PWM not GPIO
                Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL, 0); //set to min blue value using PWM not GPIO

            }
            if (buttons.JSBtapped)
            {
                TurnOff_LL1();
                TurnOff_BLR();
                TurnOff_BLG();
                TurnOff_BLB();
                TurnOn_BLB();
                Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL,
                PWM_PERIOD_CYCLES); //set to max blue value using PWM not GPIO
                //set other rbg colors to 0
                Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL, 0); //set to min red value using PWM not GPIO
                Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL, 0); //set to min green value using PWM not GPIO

            }

        }

        if (getTimerExpiredFlag())
        {
            app.timePassed++;

            if (app.state == TIMER_SCREEN)
            {
                updateTimerValue(&g_sContext, &app);

            }

            setTimerExpiredFlagFalse();
        }

        if (SWTimer_expired(&app.buzzerTimer) && app.checkBuzzer == true)
        {
            Timer_A_stopTimer(BUZZER_TIMER);
            GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN7);
            GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN7);
            SWTimer_start(&app.buzzerTimer);
            //to regenerate timer A PWM after it is overwritten by buzzer
            initPWMPins();
            initColorPWM();
            app.checkBuzzer = false;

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
    TurnOff_LLG(); //running main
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
    initJoystick();
    initPWMPins();
    initColorPWM();
    initBuzzerPWMPins();

}
/**
 * Sets up the LCD graphics display and coloring system.
 */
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
/**
 * Sets up interrupt logic for LB1
 */
void initLB1()
{
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin1 of Port 1 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P1, GPIO_PIN1);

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
/**
 * Sets up logic for LB2
 */
void initLB2()
{
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin1 of Port 1 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P1, GPIO_PIN4);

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
/**
 * Sets up interrupt logic for BB1
 */
void initBB1()
{
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin 1 of Port 5 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P5, GPIO_PIN1);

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
/**
 * Sets up interrupt logic for BB2
 */
void initBB2()
{
    // Initializing S2 (switch 2 or button 2),
    // which is on Pin5 of Port 3 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P3, GPIO_PIN5);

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
/**
 * Sets up interrupt logic for joystick button
 */
void initJSB()
{
    // Initializing S1 (switch 1 or button 1),
    // which is on Pin 1 of Port 4 (from page 37 of the Launchpad User Guide)
    GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P4, GPIO_PIN1);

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
/**
 * Initializes timer hardware and interrupts.
 */
void initTimer()
{
    // Initialize the timers needed for debouncing
    Timer32_initModule(TIMER32_1_BASE, // There are two timers, we are using the one with the index 0
            TIMER32_PRESCALER_1, // The prescaler value is 1; The clock is not divided before feeding the counter
            TIMER32_32BIT, // The counter is used in 32-bit mode; the alternative is 16-bit mode
            TIMER32_PERIODIC_MODE); //This options is irrelevant for a one-shot timer

    //Extra Credit: register the HWTimerISR() function as the ISR for Timer32_0
    Interrupt_registerInterrupt(INT_T32_INT2, HWTimerISR);

    Timer32_clearInterruptFlag(TIMER32_1_BASE);
    Timer32_enableInterrupt(TIMER32_1_BASE);
    Interrupt_enableInterrupt(INT_T32_INT2);

    //start timer
    // since the timer is in one-shot mode, restart it to get periodic behavior
    Timer32_setCount(TIMER32_1_BASE, JOYSTICK_SEC_COUNT); //faster out of 2 timer count options
    Timer32_startTimer(TIMER32_1_BASE, false);

}
/**
 * Initializes UART hardware
 */
void initUart()
{
    UART uart = UART_construct(USB_UART_INSTANCE, USB_UART_PORT, USB_UART_PINS); //from uart.h define statements
    UART_SetBaud_Enable(&uart, BAUD_9600);
    UART_clearInterruptFlag(EUSCI_A0_BASE, EUSCI_A_UART_RECEIVE_INTERRUPT_FLAG);
    UART_enableInterrupt(EUSCI_A0_BASE, EUSCI_A_UART_RECEIVE_INTERRUPT_FLAG);
    Interrupt_enableInterrupt(INT_EUSCIA0);
}
/**
 * Initializes joystick ADC
 */
void initJoystick()
{
    Joystick joystick = Joystick_construct();
    ADC14_clearInterruptFlag(ADC_INT1);

}
/**
 * Draws the title screen.
 */
void drawTitleScreen(Graphics_Context *g_sContext_p)
{
    Graphics_drawImage(g_sContext_p, &dino8BPP_UNCOMP, 24, 55);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3", -1, 15, 10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Ramaa Deshpande", -1, 15, 25,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Spring 2026", -1, 15, 40,
                        true);

}
/**
 * Draws the menu screen.
 */
void drawMenuScreen(Graphics_Context *g_sContext_p)
{
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3", -1, 15, 10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "-----------", -1, 15, 25,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "BB1: Start", -1, 15, 40, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "BB2: Instructions", -1, 15, 53,
                        true);

}
/**
 * Draws the button interrupt screen.
 */
void drawButtonScreen(Graphics_Context *g_sContext_p)
{

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - Buttons", -1, 0,
                        10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Press various buttons", -1, 0,
                        25, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "to toggle different", -1, 0,
                        40, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "LEDs", -1, 0, 53, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "LB1: LL1", -1, 0, 65, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "BB1: BLR", -1, 0, 75, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "BB2: BLG", -1, 0, 85, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "JSB: BLB", -1, 0, 95, true);

}
/**
 * Draws the timer interrupt screen.
 */
void drawTimerScreen(Graphics_Context *g_sContext_p, Application *app)
{

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - HW Timer", -1, 0,
                        10, true);

    char timePassedStr[TIMER_COLORMIXER_ARRAY_VAL];
    sprintf(timePassedStr, "%d", app->timePassed);

    Graphics_drawString(g_sContext_p, (int8_t*) "Timer Count", -1, 0, 40, true);
    Graphics_drawString(g_sContext_p, (int8_t*) timePassedStr, -1, 75, 40,
                        true);

}
/**
 * Writes the timer passed on the timer screen
 */
void updateTimerValue(Graphics_Context *g_sContext_p, Application *app)
{
    Graphics_Rectangle R;
    R.xMin = 75;
    R.xMax = 127;
    R.yMin = 40;
    R.yMax = 50;

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
    Graphics_fillRectangle(g_sContext_p, &R);

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);

    char timePassedStr[TIMER_COLORMIXER_ARRAY_VAL];
    sprintf(timePassedStr, "%d", app->timePassed);
    Graphics_drawString(g_sContext_p, (int8_t*) timePassedStr, -1, 75, 40,
                        true);
}
/**
 * Draws the UART interrupt screen.
 */
void drawUartScreen(Graphics_Context *g_sContext_p)
{
    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - UART", -1, 0, 10,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Type any character", -1, 0, 25, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "in the terminal.", -1, 0, 35, true);

    Graphics_drawString(g_sContext_p, (int8_t*) "Typed Char:", -1, 0, 100,
                        true);

    char enteredCharStr[UART_ARRAY_VAL];
    enteredCharStr[0] = getEnteredChar();
    enteredCharStr[1] = '\0';
    Graphics_drawString(g_sContext_p, (int8_t*) enteredCharStr, -1, 75, 100,
                        true);

}
/**
 * Draws the joystick interrupt screen.
 */
void drawJoystickScreen(Graphics_Context *g_sContext_p)
{
    Graphics_drawString(g_sContext_p, (int8_t*) "Move the joystick.", -1, 0, 25, true);

    char xStr[JOYSTICK_ARRAY_VAL];
    sprintf(xStr, "%d", getXCoordinate());
    char yStr[JOYSTICK_ARRAY_VAL];
    sprintf(yStr, "%d", getYCoordinate());

    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - Joystick", -1, 0,
                        10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "X Value:", -1, 0, 100, true);
    Graphics_drawString(g_sContext_p, (int8_t*) xStr, -1, 65, 100, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Y Value:", -1, 0, 115, true);
    Graphics_drawString(g_sContext_p, (int8_t*) yStr, -1, 65, 115, true);

}
/**
 * Draws the Color Mixer screen.
 */
void drawColorMixerScreen(Graphics_Context *g_sContext_p, Application *app)
{
    Graphics_drawString(g_sContext_p, (int8_t*) "Use joystick or JSB", -1, 0, 25, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "to select a color.", -1, 0, 35, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Press BB1/BB2 to", -1, 0, 45, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "change color values.", -1, 0, 55, true);


    char redStr[TIMER_COLORMIXER_ARRAY_VAL];
    sprintf(redStr, "%03d", app->redVal);
    char greenStr[TIMER_COLORMIXER_ARRAY_VAL];
    sprintf(greenStr, "%03d", app->greenVal);
    char blueStr[TIMER_COLORMIXER_ARRAY_VAL];
    sprintf(blueStr, "%03d", app->blueVal);

    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3 - Color", -1, 0, 10,
                        true);
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_RED);
    Graphics_drawString(g_sContext_p, (int8_t*) "Red:", -1, 0, 85, true);
    Graphics_drawString(g_sContext_p, (int8_t*) redStr, -1, 25, 85, true);

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_GREEN);
    Graphics_drawString(g_sContext_p, (int8_t*) "Green:", -1, 0, 100, true);
    Graphics_drawString(g_sContext_p, (int8_t*) greenStr, -1, 38, 100, true);

    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLUE);
    Graphics_drawString(g_sContext_p, (int8_t*) "Blue:", -1, 0, 115, true);
    Graphics_drawString(g_sContext_p, (int8_t*) blueStr, -1, 32, 115, true);

}
/**
 * Draws the instructions screen.
 */
void drawInstructionsScreen(Graphics_Context *g_sContext_p)
{

    Graphics_drawString(g_sContext_p, (int8_t*) "Project 3", -1, 0, 10, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Read the instructions", -1, 0,
                        20, true);
    Graphics_drawString(g_sContext_p, (int8_t*) "on each screen to", -1, 0, 30,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "play the game.", -1, 0, 40,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "Press LB2 to move", -1, 0, 50,
                        true);
    Graphics_drawString(g_sContext_p, (int8_t*) "to the next screen.", -1, 0,
                        60, true);

    Graphics_drawString(g_sContext_p, (int8_t*) "Press BB2 to return.", -1, 0,
                        110, true);

}
/**
 * Controls the cursor for Color Mixer Screen.
 * Extra Credit (from Piazza): Implements joystick up/down to select a color.
 */
void moveCursorDownLogic(buttons_t buttons, Application *app) //for color mixer screen
{

    if (app->cursorState == RED_CURSOR) //for red
    {
        app->cursorState = GREEN_CURSOR; //move to green option

    }
    else if (app->cursorState == GREEN_CURSOR)
    {
        app->cursorState = BLUE_CURSOR; //move to blue option
    }
    else if (app->cursorState == BLUE_CURSOR)
    {
        app->cursorState = RED_CURSOR; //wrap back to red
    }

}
/**
 * Controls the cursor for Color Mixer Screen when joystick is pressed up.
 * Extra Credit (from Piazza): Implements joystick up/down to select a color.
 */
void moveCursorUpLogic(buttons_t buttons, Application *app) //for color mixer screen
{
    if (app->cursorState == RED_CURSOR)
    {
        app->cursorState = BLUE_CURSOR;
    }
    else if (app->cursorState == GREEN_CURSOR)
    {
        app->cursorState = RED_CURSOR;
    }
    else if (app->cursorState == BLUE_CURSOR)
    {
        app->cursorState = GREEN_CURSOR;
    }

}

/**
 * Draws the cursor for Color Mixer Screen.
 */
void drawCursorLogic(Graphics_Context *g_sContext_p, Application *app)
{
    if (app->cursorState == RED_CURSOR)
    {
        //erase blue and green
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 115, true);
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 100, true);
        //draw red cursor
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_RED);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 85, true);
    }
    else if (app->cursorState == GREEN_CURSOR)
    {
        //erase red and blue
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 85, true);
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 115, true);
        //draw green cursor
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_GREEN);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 100, true);
    }
    else if (app->cursorState == BLUE_CURSOR)
    {
        //erase red and green
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 100, true);
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLACK);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 85, true);
        //draw blue cursor
        Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_BLUE);
        Graphics_drawString(g_sContext_p, (int8_t*) "<", -1, 60, 115, true);
    }
    //reset to white
    Graphics_setForegroundColor(g_sContext_p, GRAPHICS_COLOR_WHITE);

}
/**
 * Controls RGB values and updates the respective color brightness on BLED.
 */
void colorValLogic(buttons_t buttons, Application *app)
{
    if (buttons.BB1tapped)
    {
        if (app->cursorState == RED_CURSOR && app->redVal <= COLOR_VAL_MAX)
        {
            app->redVal += COLOR_VAL_INCREASE;
            app->redDutyCycleVal = (app->redVal * PWM_PERIOD_CYCLES)
                    / COLOR_VAL_RANGE;
            //use updated duty cycle
            Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL,
                                    app->redDutyCycleVal); //from timer_a.h

        }
        else if (app->cursorState
                == GREEN_CURSOR&& app->greenVal <= COLOR_VAL_MAX)
        {
            app->greenVal += COLOR_VAL_INCREASE;
            app->greenDutyCycleVal = (app->greenVal * PWM_PERIOD_CYCLES)
                    / COLOR_VAL_RANGE;
            //use updated duty cycle
            Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL,
                                    app->greenDutyCycleVal); //from timer_a.h

        }
        else if (app->cursorState
                == BLUE_CURSOR&& app->blueVal <= COLOR_VAL_MAX)
        {
            app->blueVal += COLOR_VAL_INCREASE;
            app->blueDutyCycleVal = (app->blueVal * PWM_PERIOD_CYCLES)
                    / COLOR_VAL_RANGE;
            //use updated duty cycle
            Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL,
                                    app->blueDutyCycleVal); //from timer_a.h

        }
    }
    else if (buttons.BB2tapped)
    {
        if (app->cursorState == RED_CURSOR && app->redVal >= COLOR_VAL_MIN)
        {
            app->redVal -= COLOR_VAL_INCREASE;
            app->redDutyCycleVal = (app->redVal * PWM_PERIOD_CYCLES)
                    / COLOR_VAL_RANGE;
            //use updated duty cycle
            Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL,
                                    app->redDutyCycleVal); //from timer_a.h
        }
        else if (app->cursorState
                == GREEN_CURSOR&& app->greenVal >= COLOR_VAL_MIN)
        {
            app->greenVal -= COLOR_VAL_INCREASE;
            app->greenDutyCycleVal = (app->greenVal * PWM_PERIOD_CYCLES)
                    / COLOR_VAL_RANGE;
            //use updated duty cycle
            Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL,
                                    app->greenDutyCycleVal); //from timer_a.h
        }
        else if (app->cursorState
                == BLUE_CURSOR&& app->blueVal >= COLOR_VAL_MIN)
        {
            app->blueVal -= COLOR_VAL_INCREASE;
            app->blueDutyCycleVal = (app->blueVal * PWM_PERIOD_CYCLES)
                    / COLOR_VAL_RANGE;
            //use updated duty cycle
            Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL,
                                    app->blueDutyCycleVal); //from timer_a.h
        }

    }
}
/**
 * Sets up PWM to run BLED
 */
void initColorPWM()
{
    Timer_A_PWMConfig pwmConfig_red;
    pwmConfig_red.clockSource =
    TIMER_A_CLOCKSOURCE_SMCLK;  // The source clock is the system clock (3MHz)
    pwmConfig_red.clockSourceDivider = TIMER_A_CLOCKSOURCE_DIVIDER_24;
    pwmConfig_red.compareOutputMode =
    TIMER_A_OUTPUTMODE_RESET_SET;  // The OC mode. We choose this such that we
                                   // can achieve the waveform we are
                                   // interested in.
    pwmConfig_red.compareRegister =
    RED_CHANNEL;  // The output register used for OC operation. The programmer
                  // does not choose this.
    pwmConfig_red.timerPeriod =
    PWM_PERIOD_CYCLES;  // The # of counter cycles in one PWM round (period of
                        // PWM in terms of counter cycle)
    pwmConfig_red.dutyCycle = 0; // The OC value. This is the value that when the
                                 // counter hits it, something happens to the waveform

    Timer_A_PWMConfig pwmConfig_blu;
    pwmConfig_blu.clockSource =
    TIMER_A_CLOCKSOURCE_SMCLK;  // The source clock is the system clock (3MHz)
    pwmConfig_blu.clockSourceDivider = TIMER_A_CLOCKSOURCE_DIVIDER_24;
    pwmConfig_blu.compareOutputMode =
    TIMER_A_OUTPUTMODE_RESET_SET;  // The OC mode. We choose this such that we
    // can achieve the waveform we are
    // interested in.
    pwmConfig_blu.compareRegister =
    BLU_CHANNEL;  // The output register used for OC operation. The programmer
                  // does not choose this.
    pwmConfig_blu.timerPeriod =
    PWM_PERIOD_CYCLES;  // The # of counter cycles in one PWM round (period of
                        // PWM in terms of counter cycle)
    pwmConfig_blu.dutyCycle = 0; // The OC value. This is the value that when the
                                 // counter hits it, something happens to the waveform

    Timer_A_PWMConfig pwmConfig_green;
    pwmConfig_green.clockSource =
    TIMER_A_CLOCKSOURCE_SMCLK;  // The source clock is the system clock (3MHz)
    pwmConfig_green.clockSourceDivider = TIMER_A_CLOCKSOURCE_DIVIDER_24;
    pwmConfig_green.compareOutputMode =
    TIMER_A_OUTPUTMODE_RESET_SET;  // The OC mode. We choose this such that we
    // can achieve the waveform we are
    // interested in.
    pwmConfig_green.compareRegister =
    GREEN_CHANNEL;  // The output register used for OC operation. The programmer
                    // does not choose this.
    pwmConfig_green.timerPeriod =
    PWM_PERIOD_CYCLES;  // The # of counter cycles in one PWM round (period of
                        // PWM in terms of counter cycle)
    pwmConfig_green.dutyCycle = 0; // The OC value. This is the value that when the
                                   // counter hits it, something happens to the waveform

    //this part must be called after initPWMPins, so initColorPWM must be called after the function
    // The below line starts generating the pulse
    Timer_A_generatePWM(BLU_TIMER, &pwmConfig_blu);
    // The below line starts generating the pulse
    Timer_A_generatePWM(RED_TIMER, &pwmConfig_red);
    // The below line starts generating the pulse
    Timer_A_generatePWM(GREEN_TIMER, &pwmConfig_green);
}
/**
 * Sets up PWM to run buzzer
 */
void initBuzzerPWM()
{
    Timer_A_PWMConfig pwmConfig_buzzer;
    pwmConfig_buzzer.clockSource =
    TIMER_A_CLOCKSOURCE_SMCLK;
    pwmConfig_buzzer.clockSourceDivider = TIMER_A_CLOCKSOURCE_DIVIDER_24;
    pwmConfig_buzzer.compareOutputMode =
    TIMER_A_OUTPUTMODE_RESET_SET;
    pwmConfig_buzzer.compareRegister =
    BUZZER_CHANNEL;
    pwmConfig_buzzer.timerPeriod =
    BUZZER_PWM_PERIOD_CYCLES;
    pwmConfig_buzzer.dutyCycle =
    BUZZER_COMPARE_CYCLES;
    Timer_A_generatePWM(BUZZER_TIMER, &pwmConfig_buzzer);

}
/**
 * Sets up RGB LED PWM pins.
 */
void initPWMPins()
{
    // For the Blue LED, we first configure it as a GPIO and turn it off
    // Then, we configure it to work as output channel of a timer
    // The blue LED on booster is wired to Port 5, Pin 6, we cannot change this as
    // the programmer BLUE LED
    GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN6);
    GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN6);
    GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P5, GPIO_PIN6,
    GPIO_PRIMARY_MODULE_FUNCTION);
    //red led
    GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN6);
    GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN6);
    GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN6,
    GPIO_PRIMARY_MODULE_FUNCTION);
    //green led
    GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN4);
    GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN4);
    GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN4,
    GPIO_PRIMARY_MODULE_FUNCTION);
}
/**
 * Sets up buzzer LED PWM pins.
 */
void initBuzzerPWMPins()
{
    GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN7);
    GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN7);
    GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN7,
    GPIO_PRIMARY_MODULE_FUNCTION);
}
/**
 * Turns off all colors on BLED
 */
void resetBLED()
{
    Timer_A_setCompareValue(RED_TIMER, RED_CHANNEL, 0);
    Timer_A_setCompareValue(GREEN_TIMER, GREEN_CHANNEL, 0);
    Timer_A_setCompareValue(BLU_TIMER, BLU_CHANNEL, 0);
}
/**
 * Controls the buzzer sound.
 * Extra Credit: Play a 1 second buzzer every time LB2 is pressed to go to a new screen.
 */
void playBuzzer(Application *app)
{
    initBuzzerPWMPins();   //reset pins to output high
    initBuzzerPWM();
    SWTimer_start(&app->buzzerTimer);
    app->checkBuzzer = true; //set to expired after playing
}
/**
 * Extra Credit (from Piazza): Prints the proper message to the MobaXterm terminal while displaying
 * the menu screen.
 *
 */
void printTerminalInstructions(UART *uart_p)
{
    //print to terminal
    char str[] =
            "\r\nType any character in the terminal to see it on the LCD";
    int i = 0;
    for (i = 0; str[i] != '\0'; i++)
    {
        while (!UART_canSend(uart_p))
        {
            //do nothing until UART can send
        }
        UART_sendChar(uart_p, str[i]);
    }
}
