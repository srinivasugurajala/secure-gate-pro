
#include "motor.h"
#include "delay.h"

/*
 * FUNCTION: motor_on()
 * PURPOSE : Switch ON the door motor.
 * INPUT   : forward
 *           1 - Rotate motor in forward direction (Door Open).
 *           0 - Rotate motor in reverse direction (Door Close).
 * PROCESS : Enables the motor and sets IN1/IN2 pins
 *           according to the required rotation direction.
 * OUTPUT  : Motor starts rotating in the selected direction.
 */
static void motor_on(u8 forward)
{
#if MOTOR_EN_ENABLED
    IOSET0 = MOTOR_EN;              /* Enable motor driver */
#endif
    if (forward) { IOSET0 = MOTOR_IN1; IOCLR0 = MOTOR_IN2; }
    else         { IOCLR0 = MOTOR_IN1; IOSET0 = MOTOR_IN2; }
}

/*
 * FUNCTION: motor_off()
 * PURPOSE : Stop the door motor.
 * INPUT   : None.
 * PROCESS : Clears motor direction pins and disables
 *           the motor driver when enable control is used.
 * OUTPUT  : Motor stops rotating.
 */
static void motor_off(void)
{
    IOCLR0 = MOTOR_IN1 | MOTOR_IN2;
#if MOTOR_EN_ENABLED
    IOCLR0 = MOTOR_EN;
#endif
}

/*
 * FUNCTION: Motor_Init()
 * PURPOSE : Initialize motor and door switch GPIO pins.
 * INPUT   : None.
 * PROCESS : First keeps motor outputs LOW, configures
 *           motor pins as outputs and door switch as input.
 * OUTPUT  : Motor is initialized in OFF condition.
 */
void Motor_Init(void)
{
    motor_off();                                   /* Drive low before the pins become outputs */
    IODIR0 |= MOTOR_IN1 | MOTOR_IN2;               /* Configure motor direction pins as outputs */
#if MOTOR_EN_ENABLED
    IODIR0 |= MOTOR_EN;                            /* Configure motor enable pin as output */
#endif
#if DOOR_SWITCH_ENABLED
    IODIR0 &= ~DOOR_SW;                            /* Configure door switch pin as input */
#endif
    motor_off();                                   /* Ensure motor remains OFF after initialization */
}

/*
 * FUNCTION: Door_Open()
 * PURPOSE : Open the door using the motor.
 * INPUT   : None.
 * PROCESS : Runs motor in forward direction for
 *           DOOR_OPEN_MS milliseconds and then stops it.
 * OUTPUT  : Door opens for the configured duration.
 */
void Door_Open(void)
{
    motor_on(1);                   /* Start motor in forward direction */
    delay_ms(DOOR_OPEN_MS);        /* Wait for configured door opening time */
    motor_off();                   /* Stop motor */
}

/*
 * FUNCTION: door_is_closed()
 * PURPOSE : Check whether the door is in closed position.
 * INPUT   : None.
 * PROCESS : Reads the door switch input pin.
 *           LOW (0) indicates that the door is closed.
 * OUTPUT  : Returns 1 if door is closed, otherwise 0.
 */
#if DOOR_SWITCH_ENABLED
static u8 door_is_closed(void) { return (IOPIN0 & DOOR_SW) == 0; }
#endif

/*
 * FUNCTION: Door_Close()
 * PURPOSE : Close the door using the motor.
 * INPUT   : None.
 * PROCESS : 
 *           If door switch is enabled:
 *           1. Run motor in reverse direction.
 *           2. Check door switch at regular intervals.
 *           3. When switch indicates closed, wait 20 ms.
 *           4. Check again to avoid false detection due to switch bounce.
 *           5. Stop motor and return closing status.
 *
 *           If door switch is disabled:
 *           1. Run motor for DOOR_CLOSE_MS milliseconds.
 *           2. Stop motor after the configured duration.
 *
 * OUTPUT  :
 *           1 - Door closed successfully (or timed operation completed).
 *           0 - Door did not reach the closed switch condition.
 */
u8 Door_Close(void)
{
#if DOOR_SWITCH_ENABLED
    u32 t;
    u8 closed = 0;

    motor_on(0);                                  /* Start motor in reverse direction */
    for (t = 0; t < DOOR_CLOSE_MS && !closed; t += 10) {
        delay_ms(10);                             /* Wait before checking door switch */
        if (door_is_closed()) {                   /* Check whether door reached closed position */
            delay_ms(20);                         /* Debounce: wait for 20 ms */
            t += 20;
            closed = door_is_closed();            /* Confirm that door is still closed */
        }
    }
    motor_off();                                  /* Stop motor after closing operation */
    return closed;                                /* Return door closing status */
#else
    motor_on(0);                                  /* Start motor in reverse direction */
    delay_ms(DOOR_CLOSE_MS);                      /* Run motor for configured closing time */
    motor_off();                                  /* Stop motor */
    return 1;                                     /* Return success when timed operation completes */
#endif
}

/*
 * FUNCTION: Door_Deny()
 * PURPOSE : Perform door denial/locking movement.
 * INPUT   : None.
 * PROCESS : Runs motor in reverse direction for
 *           DOOR_DENY_MS milliseconds and then stops it.
 * OUTPUT  : Door motor stops after the denial operation.
 */
void Door_Deny(void)
{
    motor_on(0);                   /* Start motor in reverse direction */
    delay_ms(DOOR_DENY_MS);        /* Wait for configured denial duration */
    motor_off();                   /* Stop motor */
}
