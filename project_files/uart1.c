
// uart1.c

/*
 * FILE NAME : uart1.c
 * MODULE    : UART1 Communication Driver
 * PURPOSE   : Provides UART1 initialization, data transmission,
 *             string transmission, receive and buffer flush operations.
 *
 * UART1 is used for serial communication with external devices,
 * such as the R305 fingerprint sensor or PC logging, depending
 * on the system configuration.
 */

#include "types.h"
#include "uart1.h"
#include "uart1_defines.h"
#include "delay.h"


/*
 * FUNCTION: UART1_Init()
 * PURPOSE : Initialize UART1 communication.
 * INPUT   : baud - Required baud rate.
 *           Example: 9600 or 57600.
 *
 * PROCESS :
 * 1. Calculate baud-rate divisor using peripheral clock frequency.
 * 2. Configure TXD1 and RXD1 pins for UART1 operation.
 * 3. Enable Divisor Latch Access Bit (DLAB).
 * 4. Load baud-rate divisor into U1DLL and U1DLM registers.
 * 5. Configure 8-bit data communication.
 * 6. Enable and reset UART FIFO buffers.
 *
 * OUTPUT  : UART1 is ready for serial communication.
 * CONFIGURATION: 8 data bits, 1 stop bit, no parity (8N1).
 */
void UART1_Init(u32 baud)
{
	u16 divisor = (u16)(PCLK_FREQ / (16 * baud)); /* Calculate baud-rate divisor */

	PINSEL0 &= ~UART1_PINSEL_MASK;    /* Clear previous UART1 pin configuration */
	PINSEL0 |= TXD1_PIN | RXD1_PIN;   /* Configure TXD1 and RXD1 pins */

	U1LCR = (1 << DLAB_BIT) | WORD_LEN_8BIT; /* Enable divisor latch and select 8-bit data */

	U1DLL = divisor & 0xFF;           /* Load lower 8 bits of baud divisor */
	U1DLM = (divisor >> 8) & 0xFF;    /* Load upper 8 bits of baud divisor */

	U1LCR = WORD_LEN_8BIT;             /* Disable DLAB and select 8-bit data format */
	U1FCR = 0x07;                      /* Enable and reset TX/RX FIFOs */
}


/*
 * FUNCTION: UART1_Flush()
 * PURPOSE : Clear unwanted or previously received UART1 data.
 * INPUT   : None.
 *
 * PROCESS :
 * 1. Check Data Ready (DR) bit in UART1 Line Status Register.
 * 2. If data is available, read it from the receive buffer.
 * 3. Continue until no unread data remains.
 *
 * OUTPUT  : UART1 receive buffer is cleared.
 */
void UART1_Flush(void)
{
	volatile u8 d;

	while (U1LSR & (1 << DR_BIT))
		d = U1RBR;                    /* Read and discard received byte */

	(void)d;                          /* Avoid unused-variable warning */
}


/*
 * FUNCTION: UART1_SendChar()
 * PURPOSE : Transmit one character through UART1.
 * INPUT   : ch - Character or byte to transmit.
 *           Example: 'A', '1', or '\n'.
 *
 * PROCESS :
 * 1. Check Transmitter Holding Register Empty (THRE) bit.
 * 2. Wait until UART1 transmitter is ready.
 * 3. Write the character into UART1 Transmit Holding Register.
 *
 * OUTPUT  : One character is transmitted through UART1.
 */
void UART1_SendChar(u8 ch)
{
	while (!(U1LSR & (1 << THRE_BIT))); /* Wait until transmitter is ready */

	U1THR = ch;                         /* Load character for transmission */
}


/*
 * FUNCTION: UART1_TxStr()
 * PURPOSE : Transmit a complete null-terminated string through UART1.
 * INPUT   : p - Pointer to the string.
 *           Example: "R305 READY".
 *
 * PROCESS :
 * 1. Read characters one by one.
 * 2. Transmit each character using UART1_SendChar().
 * 3. Stop when the null character '\0' is reached.
 *
 * OUTPUT  : Complete string is transmitted through UART1.
 */
void UART1_TxStr(cs8 *p)
{
	while (*p)
		UART1_SendChar((u8)*p++);      /* Transmit current character and move to next */
}


/*
 * FUNCTION: UART1_ReadTimeout()
 * PURPOSE : Receive one byte from UART1 with a timeout.
 *
 * INPUT   : ch          - Pointer to store received character.
 *           timeout_ms  - Maximum waiting time in milliseconds.
 *           Example: 1000 means wait up to 1 second.
 *
 * PROCESS :
 * 1. Calculate polling count using 20 microsecond intervals.
 * 2. Check the Data Ready (DR) bit repeatedly.
 * 3. If data is available, read the received byte.
 * 4. If no data arrives within the timeout, stop waiting.
 *
 * OUTPUT  :
 * 1 - Data received successfully; received byte is stored in *ch.
 * 0 - Timeout occurred; no data received.
 */
u8 UART1_ReadTimeout(u8 *ch, u32 timeout_ms)
{
	u32 n = timeout_ms * 50;             /* 20 us per poll */

	while (n--) {
		if (U1LSR & (1 << DR_BIT)) {     /* Check whether received data is available */
			*ch = U1RBR;                 /* Read received byte */
			return 1;                    /* Return success */
		}

		delay_us(20);                    /* Wait before next receive check */
	}

	return 0;                            /* Return failure when timeout expires */
}

