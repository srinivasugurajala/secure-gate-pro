
// r305.c
/*
 * FILE NAME : r305.c
 * MODULE    : R305 Fingerprint Sensor Communication Driver
 * PURPOSE   : Communicates with the R305 fingerprint sensor through UART.
 *
 * MAIN OPERATIONS:
 * 1. Verify sensor password.
 * 2. Capture fingerprint image.
 * 3. Convert image into character data.
 * 4. Generate fingerprint model.
 * 5. Store fingerprint template.
 * 6. Search for a matching fingerprint.
 * 7. Delete fingerprint templates.
 * 8. Detect the sensor UART port and baud rate automatically.
 */

#include "types.h"
#include "board_config.h"
#include "r305.h"
#include "r305_defines.h"
#include "uart0.h"
#include "uart1.h"
#include "delay.h"

/* Selected UART interface: 0 = UART0, 1 = UART1.
   R305_AutoDetect() updates this value after detecting the sensor. */
u8  r305_uart = R305_UART;

/* Current communication baud rate of the R305 sensor. */
u32 r305_baud = R305_BAUD;

/* Sensor communication password used for verification. */
u32 r305_pass = R305_PASS;

/* Password verification status:
   0 = Password not verified, 1 = Password verified. */
u8  r305_pwd_ok = 0;

/* Maximum waiting time for receiving sensor response. */
static u32 r305_timeout_ms = R305_XFER_TIMEOUT_MS;


/*
 * FUNCTION: R305_Flush()
 * PURPOSE : Clear unwanted or previously received UART data.
 * INPUT   : None.
 * PROCESS : Selects UART0 or UART1 according to r305_uart.
 * OUTPUT  : Selected UART receive buffer is flushed.
 */
static void R305_Flush(void)            { if (r305_uart == 0) U0_Flush();        else UART1_Flush(); }

/*
 * FUNCTION: R305_Send()
 * PURPOSE : Send one byte to the fingerprint sensor.
 * INPUT   : c - Data byte to transmit.
 * PROCESS : Sends the byte through the selected UART.
 * OUTPUT  : One byte is transmitted to the R305 module.
 */
static void R305_Send(u8 c)             { if (r305_uart == 0) U0_Tx(c);          else UART1_SendChar(c); }

/*
 * FUNCTION: R305_Read()
 * PURPOSE : Receive one byte from the fingerprint sensor.
 * INPUT   : p  - Pointer where received byte is stored.
 *           ms - Maximum waiting time in milliseconds.
 * OUTPUT  : Returns UART read status.
 *           1 = Byte received successfully.
 *           0 = Timeout or no byte received.
 */
static u8   R305_Read(u8 *p, u32 ms)    { return (r305_uart == 0) ? U0_ReadTimeout(p, ms) : UART1_ReadTimeout(p, ms); }


/*
 * FUNCTION: r305_xfer()
 * PURPOSE : Send a complete command packet and receive sensor response.
 * INPUT   : cmd      - Pointer to command packet.
 *           cmd_len  - Number of command bytes.
 *           resp     - Pointer to response buffer.
 *           resp_len - Expected response length.
 * PROCESS : 
 *           1. Flush previous UART data.
 *           2. Transmit command bytes.
 *           3. Receive the expected response bytes.
 *           4. Check response header.
 *           5. Return confirmation code or timeout error.
 * OUTPUT  : Sensor confirmation code.
 *           R305_TIMEOUT is returned if communication fails.
 */
static u8 r305_xfer(const u8 *cmd, u8 cmd_len, u8 *resp, u8 resp_len)
{
	u8 i, ok = 1;

	R305_Flush();                                      /* Clear old UART data */
	for (i = 0; i < cmd_len; i++)
		R305_Send(cmd[i]);                             /* Transmit command packet */
	for (i = 0; i < resp_len; i++) {
		if (!R305_Read(&resp[i], r305_timeout_ms)) { ok = 0; break; }
	}
	if (ok && (resp[0] != R305_HEADER_HI || resp[1] != R305_HEADER_LO))
		ok = 0;                                         /* Reject invalid response header */
	return ok ? resp[R305_CONFIRM_IDX] : R305_TIMEOUT;
}


/*
 * FUNCTION: r305_build()
 * PURPOSE : Construct an R305 command packet.
 * INPUT   : cmd      - Destination command buffer.
 *           len_field- Packet length field.
 *           params   - Pointer to command parameters.
 *           nparams  - Number of parameter bytes.
 * PROCESS :
 *           1. Add packet header.
 *           2. Add sensor address.
 *           3. Add command packet identifier.
 *           4. Add length field.
 *           5. Add instruction parameters.
 *           6. Calculate and append checksum.
 * OUTPUT  : Returns the total command packet length.
 */
static u8 r305_build(u8 *cmd, u8 len_field, const u8 *params, u8 nparams)
{
	u16 sum = R305_PID_COMMAND + len_field;
	u8 i, n = 0;

	/* Add packet header bytes */
	cmd[n++] = R305_HEADER_HI;  cmd[n++] = R305_HEADER_LO;

	/* Add sensor address bytes */
	cmd[n++] = R305_ADDR_0;     cmd[n++] = R305_ADDR_1;
	cmd[n++] = R305_ADDR_2;     cmd[n++] = R305_ADDR_3;

	/* Add command packet identifier and length */
	cmd[n++] = R305_PID_COMMAND;
	cmd[n++] = 0x00;            cmd[n++] = len_field;

	/* Add instruction parameters and calculate checksum */
	for (i = 0; i < nparams; i++) { cmd[n++] = params[i]; sum += params[i]; }

	/* Append checksum high byte and low byte */
	cmd[n++] = (u8)(sum >> 8);
	cmd[n++] = (u8)(sum & 0xFF);
	return n;
}


/*
 * FUNCTION: r305_verify_pwd()
 * PURPOSE : Verify communication password of the R305 sensor.
 * INPUT   : pw - 32-bit sensor password.
 * PROCESS : Creates password verification command and sends it.
 * OUTPUT  : Returns sensor confirmation code.
 *           R305_OK indicates successful password verification.
 */
static u8 r305_verify_pwd(u32 pw)
{
	u8 p[5];
	u8 cmd[9 + 5 + 2], resp[R305_RESP_LEN], n;

	p[0] = R305_INSTR_VFY_PWD;                 /* Password verification instruction */
	p[1] = (u8)(pw >> 24); p[2] = (u8)(pw >> 16); p[3] = (u8)(pw >> 8); p[4] = (u8)pw;

	n = r305_build(cmd, 0x07, p, 5);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_CollectImage()
 * PURPOSE : Capture fingerprint image from the sensor.
 * INPUT   : None.
 * PROCESS : Sends the image capture instruction to R305.
 * OUTPUT  : Returns sensor confirmation code.
 *           R305_OK indicates successful image capture.
 *           Other codes indicate no finger, image error or communication issue.
 */
u8 R305_CollectImage(void)
{
	u8 p[1] = {R305_INSTR_GEN_IMG};
	u8 cmd[9 + 1 + 2], resp[R305_RESP_LEN], n;

	n = r305_build(cmd, 0x03, p, 1);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_GenerateChar()
 * PURPOSE : Convert captured fingerprint image into character data.
 * INPUT   : buffer_id - Character buffer number.
 *             Commonly 1 or 2, depending on the operation.
 * PROCESS : Sends image-to-character conversion command.
 * OUTPUT  : Returns sensor confirmation code.
 */
u8 R305_GenerateChar(u8 buffer_id)
{
	u8 p[2] = {R305_INSTR_GEN_CHAR, 0};
	u8 cmd[9 + 2 + 2], resp[R305_RESP_LEN], n;

	p[1] = buffer_id;                         /* Select character buffer */
	n = r305_build(cmd, 0x04, p, 2);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_RegModel()
 * PURPOSE : Generate fingerprint model from character buffers.
 * INPUT   : None.
 * PROCESS : Sends the model registration instruction.
 * OUTPUT  : Returns sensor confirmation code.
 *           R305_OK indicates successful model generation.
 */
u8 R305_RegModel(void)
{
	u8 p[1] = {R305_INSTR_REG_MODEL};
	u8 cmd[9 + 1 + 2], resp[R305_RESP_LEN], n;

	n = r305_build(cmd, 0x03, p, 1);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_StoreTemplate()
 * PURPOSE : Store generated fingerprint model in sensor memory.
 * INPUT   : buffer_id - Character buffer containing fingerprint model.
 *           page_id   - Memory location where template is stored.
 * PROCESS : Sends store instruction with buffer and page ID.
 * OUTPUT  : Returns sensor confirmation code.
 *           R305_OK indicates successful storage.
 */
u8 R305_StoreTemplate(u8 buffer_id, u16 page_id)
{
	u8 p[4];
	u8 cmd[9 + 4 + 2], resp[R305_RESP_LEN], n;

	p[0] = R305_INSTR_STORE; p[1] = buffer_id;
	p[2] = (u8)(page_id >> 8); p[3] = (u8)(page_id & 0xFF);

	n = r305_build(cmd, 0x06, p, 4);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_SearchFinger()
 * PURPOSE : Search sensor memory for a matching fingerprint.
 * INPUT   : buffer_id  - Character buffer containing scanned fingerprint.
 *           matched_id - Pointer to store matched fingerprint ID.
 * PROCESS :
 *           1. Select search buffer.
 *           2. Set starting memory page.
 *           3. Set number of pages to search.
 *           4. Send search command.
 *           5. If a match is found, extract the matching page ID.
 * OUTPUT  : 0  - Fingerprint matched successfully.
 *           -1 - No matching fingerprint or search failure.
 *           matched_id stores the matched template ID on success.
 */
s32 R305_SearchFinger(u8 buffer_id, u16 *matched_id)
{
	u8 p[6];
	u8 cmd[9 + 6 + 2], resp[R305_RESP_LEN_SEARCH], c, n;

	p[0] = R305_INSTR_SEARCH; p[1] = buffer_id;
	p[2] = (u8)(R305_SEARCH_START_PAGE >> 8); p[3] = (u8)(R305_SEARCH_START_PAGE & 0xFF);
	p[4] = (u8)(R305_SEARCH_PAGE_NUM >> 8);   p[5] = (u8)(R305_SEARCH_PAGE_NUM & 0xFF);

	n = r305_build(cmd, 0x08, p, 6);
	c = r305_xfer(cmd, n, resp, R305_RESP_LEN_SEARCH);

	if (c == R305_OK) {
		*matched_id = (u16)((resp[10] << 8) | resp[11]); /* Extract matched template ID */
		return 0;
	}
	return -1;
}


/*
 * FUNCTION: R305_DeleteTemplate()
 * PURPOSE : Delete a fingerprint template from sensor memory.
 * INPUT   : page_id - Memory page ID of the fingerprint template.
 * PROCESS : Sends delete instruction with starting page and delete count.
 * OUTPUT  : Returns sensor confirmation code.
 *           R305_OK indicates successful deletion.
 */
u8 R305_DeleteTemplate(u16 page_id)
{
	u8 p[5];
	u8 cmd[9 + 5 + 2], resp[R305_RESP_LEN], n;

	p[0] = R305_INSTR_DELETE;
	p[1] = (u8)(page_id >> 8); p[2] = (u8)(page_id & 0xFF);
	p[3] = 0x00;               p[4] = R305_DELETE_COUNT;

	n = r305_build(cmd, 0x07, p, 5);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_EmptyLibrary()
 * PURPOSE : Delete all fingerprint templates stored in sensor memory.
 * INPUT   : None.
 * PROCESS : Sends the empty-library instruction.
 * OUTPUT  : Returns sensor confirmation code.
 * WARNING : This operation removes all stored fingerprint templates.
 */
u8 R305_EmptyLibrary(void)
{
	u8 p[1] = {R305_INSTR_EMPTY};
	u8 cmd[9 + 1 + 2], resp[R305_RESP_LEN], n;

	n = r305_build(cmd, 0x03, p, 1);
	return r305_xfer(cmd, n, resp, R305_RESP_LEN);
}


/*
 * FUNCTION: R305_WaitFinger()
 * PURPOSE : Wait until a finger is placed on the sensor.
 * INPUT   : timeout_ms - Maximum waiting time in milliseconds.
 * PROCESS :
 *           1. Capture fingerprint image repeatedly.
 *           2. Wait 100 ms between attempts.
 *           3. Stop when an image is captured or communication times out.
 * OUTPUT  : R305_OK      - Finger/image detected.
 *           R305_TIMEOUT - Sensor communication timeout.
 *           R305_NO_FINGER - No finger detected within given time.
 */
u8 R305_WaitFinger(u32 timeout_ms)
{
	u8 c = R305_NO_FINGER;
	u32 waited = 0;

	while (waited < timeout_ms) {
		c = R305_CollectImage();
		if (c == R305_OK || c == R305_TIMEOUT) return c;   /* Got image, or module is not responding */
		delay_ms(100);                                     /* Wait before next sensor check */
		waited += 100;
	}
	return R305_NO_FINGER;
}


/*
 * FUNCTION: R305_WaitFingerRemoved()
 * PURPOSE : Wait until the finger is removed from the sensor.
 * INPUT   : timeout_ms - Maximum waiting time in milliseconds.
 * PROCESS :
 *           1. Check sensor repeatedly.
 *           2. Wait 100 ms between attempts.
 *           3. Return when sensor reports no finger.
 * OUTPUT  : R305_OK      - Finger successfully removed.
 *           R305_TIMEOUT - Sensor communication timeout.
 *           R305_NO_FINGER - Removal was not detected within the given time.
 */
u8 R305_WaitFingerRemoved(u32 timeout_ms)
{
	u8 c;
	u32 waited = 0;

	while (waited < timeout_ms) {
		c = R305_CollectImage();
		if (c == R305_NO_FINGER) return R305_OK;
		if (c == R305_TIMEOUT)   return R305_TIMEOUT;
		delay_ms(100);                                     /* Wait before checking again */
		waited += 100;
	}
	return R305_NO_FINGER;
}


/*
 * FUNCTION: R305_AutoDetect()
 * PURPOSE : Automatically detect R305 sensor UART port and baud rate.
 *
 * INPUT   : None.
 *
 * PROCESS :
 *           1. Check configured UART first.
 *           2. Test baud rates 9600 and 57600.
 *           3. Try the other UART if the first UART does not respond.
 *           4. Send password verification command.
 *           5. If the sensor responds, identify the working configuration.
 *           6. Try alternative sensor passwords if required.
 *           7. Configure the unused UART for PC logging.
 *
 * OUTPUT  : 1 - R305 sensor detected.
 *           0 - R305 sensor not detected.
 *
 * NOTE    : Any valid sensor response, including an error confirmation,
 *           indicates that the sensor is communicating.
 */
u8 R305_AutoDetect(void)
{
	static const u32 bauds[2] = { 9600, 57600 };
	u8 uart, b, t, c, k;
	u8 first = R305_UART;

	r305_timeout_ms = R305_PROBE_MS;              /* Use shorter timeout during detection */

	/* Try both baud rates on both UART interfaces */
	for (k = 0; k < 4; k++) {
		uart = (k < 2) ? first : (u8)(1 - first);
		b    = (u8)(k & 1);

		r305_uart = uart;
		r305_baud = bauds[b];

		/* Initialize selected UART with current test baud rate */
		if (uart == 0) U0_SetBaud(r305_baud); else UART1_Init(r305_baud);

		/* Send password verification command twice */
		for (t = 0; t < 2; t++) {
			c = r305_verify_pwd(r305_pass);
			if (c != R305_TIMEOUT) goto found;    /* Any response means sensor is present */
			delay_ms(100);
		}
	}

	/* Sensor not detected: restore default configuration */
	r305_uart = R305_UART;
	r305_baud = R305_BAUD;
	r305_pwd_ok = 0;

	/* Configure default sensor UART and PC logging UART */
	if (r305_uart == 0) { U0_SetBaud(r305_baud); UART1_Init(LOG_BAUD); }
	else                { UART1_Init(r305_baud); U0_SetBaud(LOG_BAUD); }

	r305_timeout_ms = R305_XFER_TIMEOUT_MS;       /* Restore normal communication timeout */
	return 0;

found:

	/* Sensor responded: check whether configured password is correct */
	r305_pwd_ok = (c == R305_OK);

	if (!r305_pwd_ok) {
		/* Try configured, default-zero and all-ones password values */
		static const u32 alt[3] = { R305_PASS, 0x00000000UL, 0xFFFFFFFFUL };

		for (k = 0; k < 3 && !r305_pwd_ok; k++) {
			if (r305_verify_pwd(alt[k]) == R305_OK) {
				r305_pass = alt[k];              /* Save working password */
				r305_pwd_ok = 1;
			}
		}
	}

	/* Configure the unused UART for PC log communication */
	if (r305_uart == 0) UART1_Init(LOG_BAUD); else U0_SetBaud(LOG_BAUD);

	r305_timeout_ms = R305_XFER_TIMEOUT_MS;       /* Restore normal transfer timeout */
	return 1;                                     /* R305 sensor detected successfully */
}
