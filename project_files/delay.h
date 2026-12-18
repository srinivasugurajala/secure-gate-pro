
#ifndef __DELAY_H
#define __DELAY_H

/*
 * FILE NAME: delay.h
 *
 * PURPOSE:
 *   Header file for delay functions.
 *
 * DESCRIPTION:
 *   Provides function declarations for generating
 *   millisecond and microsecond delays.
 *
 * INPUT:
 *   ms - Delay duration in milliseconds.
 *   us - Delay duration in microseconds.
 *
 * OUTPUT:
 *   No return value.
 *   Generates the specified time delay.
 */

#include "types.h"

/*
 * FUNCTION DECLARATION: delay_ms()
 * INPUT: ms - Delay in milliseconds.
 * EXAMPLE: delay_ms(1000);
 * OUTPUT: Approximately 1 second delay.
 */
void delay_ms(u32 ms);

/*
 * FUNCTION DECLARATION: delay_us()
 * INPUT: us - Delay in microseconds.
 * EXAMPLE: delay_us(100);
 * OUTPUT: Approximately 100 microseconds delay.
 */
void delay_us(u32 us);

#endif /* __DELAY_H */

