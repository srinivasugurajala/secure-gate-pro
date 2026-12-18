
/*
 * FILE NAME: keypad.h
 *
 * PURPOSE:
 *   Header file for 4x4 matrix keypad operations.
 *
 * DESCRIPTION:
 *   Provides function declarations for keypad initialization,
 *   key scanning and user input handling.
 */

#ifndef __KEYPAD_H
#define __KEYPAD_H

#include "types.h"

/*
 * FUNCTION: Init_KPM()
 *
 * PURPOSE:
 *   Initializes the 4x4 matrix keypad.
 *
 * INPUT:
 *   No external input.
 *
 * PIN CONFIGURATION:
 *   Rows    : P1.16 - P1.19
 *   Columns : P1.20 - P1.23
 *
 * OUTPUT:
 *   Keypad initialized and ready for operation.
 */
void Init_KPM(void);                                  /* 4x4 keypad: rows P1.16-19, columns P1.20-23 */

/*
 * FUNCTION: KeyScan()
 *
 * PURPOSE:
 *   Scans the keypad and detects the pressed key.
 *
 * INPUT:
 *   Key pressed by the user.
 *
 * PROCESS:
 *   Continuously scans keypad rows and columns.
 *
 * OUTPUT:
 *   Returns the detected key value.
 *   Returns 0 if the admin switch was pressed.
 *
 * NOTE:
 *   Blocks until a key or admin switch event occurs.
 */
u32  KeyScan(void);                                   /* blocks for a key; 0 if the admin switch was pressed */

/*
 * FUNCTION: Get_Input()
 *
 * PURPOSE:
 *   Reads user input through the keypad.
 *
 * INPUT:
 *   buf       - Buffer to store entered characters.
 *   max_len   - Maximum input buffer length.
 *   mask_char - Character displayed instead of actual input.
 *
 * KEY OPERATIONS:
 *   0-9 : Enter digits.
 *   #   : Confirm / Enter.
 *   *   : Backspace.
 *
 * EXAMPLE:
 *   Input: 1234
 *   Mask : ****
 *
 * OUTPUT:
 *   Returns 1 if input is completed.
 *   Returns 0 if interrupted.
 */
u8   Get_Input(s8 *buf, u8 max_len, s8 mask_char);    /* digits, '#' = enter, '*' = backspace; 0 = interrupted */

#endif /* __KEYPAD_H */

