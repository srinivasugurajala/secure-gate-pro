#
#include "delay.h"

/*
 * FUNCTION: delay_ms()
 *
 * PURPOSE:
 *   Generates a time delay in milliseconds.
 *
 * INPUT:
 *   ms - Delay duration in milliseconds.
 *
 * EXAMPLE:
 *   delay_ms(1000);
 *   Generates approximately 1 second delay.
 *
 * OUTPUT:
 *   No return value.
 *   Program execution is delayed.
 */

void delay_ms(u32 ms)
{
	u32 i;
	volatile u32 j;
	for (i = 0; i < ms; i++)
		for (j = 0; j < 6000; j++);
}

/*
 * FUNCTION: delay_us()
 *
 * PURPOSE:
 *   Generates a time delay in microseconds.
 *
 * INPUT:
 *   us - Delay duration in microseconds.
 *
 * EXAMPLE:
 *   delay_us(100);
 *   Generates approximately 100 microseconds delay.
 *
 * OUTPUT:
 *   No return value.
 *   Program execution is delayed.
 */

void delay_us(u32 us)
{
	u32 i;
	volatile u32 j;
	for (i = 0; i < us; i++)
		for (j = 0; j < 6; j++);
}
