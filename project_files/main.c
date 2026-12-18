#include "types.h"
#include "board_config.h"
#include "delay.h"
#include "lcd.h"
#include "keypad.h"
#include "uart0.h"
#include "uart1.h"
#include "i2c.h"
#include "eeprom.h"
#include "r305.h"
#include "motor.h"
#include "interrupt.h"
#include "admin.h"
#include "rtc.h"
#include <string.h>
#include <stdio.h>

static void Msg2(cs8 *l1, cs8 *l2, u32 ms)
{
    LCD_Clear();
    StrLCD(l1);
    if (l2) { LCD_SetCursor(1, 0); StrLCD(l2); }
    delay_ms(ms);
}

static u8 eeprom_ok = 0;

/* 1 = EEPROM answered and the admin PIN was loaded; 0 = EEPROM not responding (never hangs) */
static u8 Eeprom_Start(void)
{
    if (EEPROM_Init() != 0) return 0;
    EEPROM_LoadAdminPass(admin_password);
    return (u8)!i2c_error;
}

static void Log_User(cs8 *id, cs8 *text)
{
    s8 msg[48];
    sprintf(msg, "USER %s - %s", id, text);
    Log_Event(msg);
}

s32 main(void) {
    s8 input_id[ID_LEN], input_pass[PASS_LEN];
    s32 user_slot, attempts;
    u16 matched_fp_id;
    u8 invalid_ids = 0;                 /* consecutive unknown IDs  */
    u8 fp_fail[MAX_USERS];              /* consecutive fingerprint mismatches per user slot */
    u8 c, scan_ok;
    UserRecord current_user;
    u8 r305_found;
    s8 info[48];

    memset(fp_fail, 0, sizeof(fp_fail));

    /* ---- Initialize all hardware modules ---- */
    Motor_Init();                       /* first: motor stopped before anything else can move it */
    InitLCD();
    Init_KPM();
    UART_Init();                        /* both UARTs up; R305_AutoDetect() sets the final baud rates */
    UART1_Init(LOG_BAUD);
    I2C0_Init();
    RTC_Init();
    EINT0_Init();

    Msg2("SECUREGATE PRO", "INITIALIZING...", 500);

    r305_found = R305_AutoDetect();     /* finds which UART / baud the R305 answers on */
    if (r305_found) {
        sprintf(info, "R305 UART%u %u", (unsigned int)r305_uart, (unsigned int)r305_baud);
        Msg2(info, "FOUND", 1500);
    } else {
        Msg2("R305 NOT FOUND", "CHECK WIRING", 2000);
    }

    eeprom_ok = Eeprom_Start();         /* blank chip -> empty user table; never blocks */
    if (!eeprom_ok) Msg2("EEPROM ERROR", "CHECK I2C WIRING", 2000);

    Log_Banner();                       /* heading first, as in the reference log */
    Log_Event("SYSTEM STARTED");
    if (r305_found) {
        sprintf(info, "R305 DETECTED ON UART%u AT %u BAUD", (unsigned int)r305_uart, (unsigned int)r305_baud);
        Log_Event(info);
        if (!r305_pwd_ok)
            Log_Event("NOTE - R305 PASSWORD NOT VERIFIED (FINE IF UNCHANGED)");
    } else {
        Log_Event("WARNING - R305 NOT RESPONDING (UART0/1, 9600/57600)");
    }
    if (!eeprom_ok) Log_Event("WARNING - EEPROM NOT RESPONDING (CHECK I2C)");
    Log_Event("SYSTEM INITIALIZED SUCCESSFULLY");

    while (1) {
        /* EEPROM missing or lost: keep retrying, show why, never freeze on an old screen */
        if (!eeprom_ok || i2c_error) {
            eeprom_ok = Eeprom_Start();
            if (!eeprom_ok) {
                Msg2("EEPROM ERROR", "CHECK I2C WIRING", 1500);
                if (admin_menu_request) { EXTINT = 0x01; admin_menu_request = 0; }
                continue;
            }
            Log_Event("EEPROM OK");
        }

        if (admin_menu_request) {
            Admin_Menu();
            delay_ms(300);              /* let the switch bounce die out */
            EXTINT = 0x01;
            admin_menu_request = 0;
            continue;
        }

        LCD_Clear();
        StrLCD("SECUREGATE PRO");
        LCD_SetCursor(1, 0);
        StrLCD("ENTER ID: ");
        if (!Get_Input(input_id, ID_LEN, 0) || admin_menu_request) continue;

        /* ---- Stage 1: User ID ---- */
        user_slot = Find_User(input_id);
        if (user_slot == -1) {
            Msg2("INVALID ID!", 0, 0);
            Log_User(input_id, "INVALID USER ID");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            if (++invalid_ids >= MAX_ATTEMPTS) {
                invalid_ids = 0;
                System_Lockdown(LOCKDOWN_SEC);
            }
            continue;
        }
        invalid_ids = 0;

        EEPROM_LoadUser((u8)user_slot, &current_user);

        if (current_user.is_locked) {
            Msg2("ACCOUNT LOCKED!", "SEE ADMIN", 0);
            Log_User(input_id, "ACCOUNT LOCKED");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            continue;
        }
        if (fp_fail[user_slot] >= MAX_ATTEMPTS) fp_fail[user_slot] = 0;   /* stale after an admin unlock */

        Log_User(input_id, "USER ID VERIFIED");

        /* ---- Stage 2: Password ---- */
        attempts = 0;
        c = 0;                                      /* c = password accepted */
        while (attempts < MAX_ATTEMPTS) {

#include "types.h"
#include "board_config.h"
#include "delay.h"
#include "lcd.h"
#include "keypad.h"
#include "uart0.h"
#include "uart1.h"
#include "i2c.h"
#include "eeprom.h"
#include "r305.h"
#include "motor.h"
#include "interrupt.h"
#include "admin.h"
#include "rtc.h"
#include <string.h>
#include <stdio.h>

/*
 * PROJECT NAME: SecureGate Pro
 * DESCRIPTION:
 *   Intelligent Multi-Level Biometric Access Control
 *   and Intrusion Prevention System.
 *
 * AUTHENTICATION:
 *   Stage 1 - User ID
 *   Stage 2 - Password
 *   Stage 3 - Fingerprint
 *
 * HARDWARE:
 *   LPC2148 ARM7 Microcontroller
 *   4x4 Matrix Keypad
 *   LCD Display
 *   R305 Fingerprint Sensor
 *   I2C EEPROM
 *   Door Motor
 *   RTC Module
 *   UART Communication
 */

/*
 * FUNCTION: Msg2()
 *
 * PURPOSE:
 *   Displays messages on LCD.
 *
 * INPUT:
 *   l1 - First LCD line message.
 *   l2 - Second LCD line message.
 *   ms - Delay in milliseconds.
 *
 * OUTPUT:
 *   Displays the given messages on LCD.
 */

static void Msg2(cs8 *l1, cs8 *l2, u32 ms)
{
    LCD_Clear();
    StrLCD(l1);
    if (l2) { LCD_SetCursor(1, 0); StrLCD(l2); }
    delay_ms(ms);
}

/* EEPROM status: 1 = Working, 0 = Not responding */
static u8 eeprom_ok = 0;

/*
 * FUNCTION: Eeprom_Start()
 *
 * PURPOSE:
 *   Initializes EEPROM and loads administrator password.
 *
 * INPUT:
 *   No external input.
 *
 * PROCESS:
 *   1. Initialize EEPROM.
 *   2. Load administrator password.
 *   3. Check I2C communication status.
 *
 * OUTPUT:
 *   Returns 1 - EEPROM working.
 *   Returns 0 - EEPROM error.
 */

static u8 Eeprom_Start(void)
{
    if (EEPROM_Init() != 0) return 0;
    EEPROM_LoadAdminPass(admin_password);
    return (u8)!i2c_error;
}

/*
 * FUNCTION: Log_User()
 *
 * PURPOSE:
 *   Records user-related events in the system log.
 *
 * INPUT:
 *   id   - User ID.
 *   text - Event description.
 *
 * EXAMPLE:
 *   ID: 101
 *   Event: PASSWORD VERIFIED
 *
 * OUTPUT:
 *   USER 101 - PASSWORD VERIFIED
 *   Event stored in system log.
 */

static void Log_User(cs8 *id, cs8 *text)
{
    s8 msg[48];
    sprintf(msg, "USER %s - %s", id, text);
    Log_Event(msg);
}

/*
 * FUNCTION: main()
 *
 * PURPOSE:
 *   Main execution function of SecureGate Pro.
 *
 * INPUT:
 *   User ID through keypad.
 *   Password through keypad.
 *   Fingerprint through R305 sensor.
 *
 * DEFAULT ADMIN PASSWORD:
 *   1234
 *
 * AUTHENTICATION PROCESS:
 *   1. Enter User ID.
 *   2. Enter Password.
 *   3. Verify Fingerprint.
 *
 * OUTPUT:
 *   All three stages successful:
 *       ACCESS GRANTED
 *       DOOR OPENED
 *
 *   Any authentication failure:
 *       ACCESS DENIED
 *       DOOR REMAINS LOCKED
 */

s32 main(void) {

    /*
     * INPUT VARIABLES:
     * input_id   - Stores entered User ID.
     * input_pass - Stores entered password.
     *
     * user_slot  - User record location in EEPROM.
     * attempts   - Password attempt counter.
     *
     * matched_fp_id - Matched fingerprint ID.
     *
     * invalid_ids - Consecutive invalid User ID count.
     * fp_fail     - Fingerprint failure count per user.
     */

    s8 input_id[ID_LEN], input_pass[PASS_LEN];
    s32 user_slot, attempts;
    u16 matched_fp_id;
    u8 invalid_ids = 0;                 /* consecutive unknown IDs  */
    u8 fp_fail[MAX_USERS];              /* consecutive fingerprint mismatches per user slot */
    u8 c, scan_ok;
    UserRecord current_user;
    u8 r305_found;
    s8 info[48];

    /* Initialize fingerprint failure counters */
    memset(fp_fail, 0, sizeof(fp_fail));

    /*
     * HARDWARE INITIALIZATION
     *
     * 1. Motor initialization.
     * 2. LCD initialization.
     * 3. Keypad initialization.
     * 4. UART0 and UART1 initialization.
     * 5. I2C initialization.
     * 6. RTC initialization.
     * 7. External interrupt initialization.
     *
     * OUTPUT:
     *   Hardware modules initialized.
     */

    /* ---- Initialize all hardware modules ---- */
    Motor_Init();                       /* first: motor stopped before anything else can move it */
    InitLCD();
    Init_KPM();
    UART_Init();                        /* both UARTs up; R305_AutoDetect() sets the final baud rates */
    UART1_Init(LOG_BAUD);
    I2C0_Init();
    RTC_Init();
    EINT0_Init();

    Msg2("SECUREGATE PRO", "INITIALIZING...", 500);

    /*
     * FINGERPRINT SENSOR DETECTION
     *
     * INPUT:
     *   R305 fingerprint sensor connected through UART.
     *
     * PROCESS:
     *   Detects sensor UART and baud rate.
     *
     * OUTPUT:
     *   R305 FOUND
     *   or
     *   R305 NOT FOUND
     */

    r305_found = R305_AutoDetect();     /* finds which UART / baud the R305 answers on */
    if (r305_found) {
        sprintf(info, "R305 UART%u %u", (unsigned int)r305_uart, (unsigned int)r305_baud);
        Msg2(info, "FOUND", 1500);
    } else {
        Msg2("R305 NOT FOUND", "CHECK WIRING", 2000);
    }

    /*
     * EEPROM INITIALIZATION
     *
     * PROCESS:
     *   Checks EEPROM communication.
     *   Loads administrator password.
     *
     * OUTPUT:
     *   EEPROM READY
     *   or
     *   EEPROM ERROR
     */

    eeprom_ok = Eeprom_Start();         /* blank chip -> empty user table; never blocks */
    if (!eeprom_ok) Msg2("EEPROM ERROR", "CHECK I2C WIRING", 2000);

    /*
     * SYSTEM STARTUP LOGGING
     *
     * Records:
     *   System started.
     *   R305 sensor detection status.
     *   EEPROM status.
     *   System initialization status.
     */

    Log_Banner();                       /* heading first, as in the reference log */
    Log_Event("SYSTEM STARTED");
    if (r305_found) {
        sprintf(info, "R305 DETECTED ON UART%u AT %u BAUD", (unsigned int)r305_uart, (unsigned int)r305_baud);
        Log_Event(info);
        if (!r305_pwd_ok)
            Log_Event("NOTE - R305 PASSWORD NOT VERIFIED (FINE IF UNCHANGED)");
    } else {
        Log_Event("WARNING - R305 NOT RESPONDING (UART0/1, 9600/57600)");
    }
    if (!eeprom_ok) Log_Event("WARNING - EEPROM NOT RESPONDING (CHECK I2C)");
    Log_Event("SYSTEM INITIALIZED SUCCESSFULLY");

    /*
     * MAIN AUTHENTICATION LOOP
     *
     * Continuously waits for user authentication.
     * Also monitors EEPROM and administrator switch.
     */

    while (1) {

        /*
         * EEPROM ERROR HANDLING
         *
         * PROCESS:
         *   Checks EEPROM communication.
         *   Retries initialization if communication fails.
         *
         * OUTPUT:
         *   EEPROM ERROR
         *   CHECK I2C WIRING
         */

        /* EEPROM missing or lost: keep retrying, show why, never freeze on an old screen */
        if (!eeprom_ok || i2c_error) {
            eeprom_ok = Eeprom_Start();
            if (!eeprom_ok) {
                Msg2("EEPROM ERROR", "CHECK I2C WIRING", 1500);
                if (admin_menu_request) { EXTINT = 0x01; admin_menu_request = 0; }
                continue;
            }
            Log_Event("EEPROM OK");
        }

        /*
         * ADMINISTRATOR ACCESS
         *
         * INPUT:
         *   Administrator switch press.
         *   Administrator PIN.
         *
         * OUTPUT:
         *   Opens administrator menu.
         */

        if (admin_menu_request) {
            Admin_Menu();
            delay_ms(300);              /* let the switch bounce die out */
            EXTINT = 0x01;
            admin_menu_request = 0;
            continue;
        }

        /*
         * STAGE 1: USER ID AUTHENTICATION
         *
         * LCD PROMPT:
         *   SECUREGATE PRO
         *   ENTER ID:
         *
         * SAMPLE INPUT:
         *   101
         *
         * PROCESS:
         *   Reads User ID from keypad.
         *   Searches registered users in EEPROM.
         *
         * OUTPUT:
         *   Valid ID   - Continue authentication.
         *   Invalid ID - INVALID ID!
         */

        LCD_Clear();
        StrLCD("SECUREGATE PRO");
        LCD_SetCursor(1, 0);
        StrLCD("ENTER ID: ");
        if (!Get_Input(input_id, ID_LEN, 0) || admin_menu_request) continue;

        /* ---- Stage 1: User ID ---- */
        user_slot = Find_User(input_id);
        if (user_slot == -1) {
            Msg2("INVALID ID!", 0, 0);
            Log_User(input_id, "INVALID USER ID");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            if (++invalid_ids >= MAX_ATTEMPTS) {
                invalid_ids = 0;
                System_Lockdown(LOCKDOWN_SEC);
            }
            continue;
        }
        invalid_ids = 0;

        /* Load registered user details from EEPROM */
        EEPROM_LoadUser((u8)user_slot, &current_user);

        /*
         * ACCOUNT LOCK CHECK
         *
         * CONDITION:
         *   User account is locked.
         *
         * OUTPUT:
         *   ACCOUNT LOCKED!
         *   SEE ADMIN
         */

        if (current_user.is_locked) {
            Msg2("ACCOUNT LOCKED!", "SEE ADMIN", 0);
            Log_User(input_id, "ACCOUNT LOCKED");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            continue;
        }
        if (fp_fail[user_slot] >= MAX_ATTEMPTS) fp_fail[user_slot] = 0;   /* stale after an admin unlock */

        Log_User(input_id, "USER ID VERIFIED");

        /*
         * STAGE 2: PASSWORD AUTHENTICATION
         *
         * LCD PROMPT:
         *   ENTER PASS:
         *
         * SAMPLE INPUT:
         *   1111
         *
         * PROCESS:
         *   Compares entered password with EEPROM password.
         *
         * MAXIMUM ATTEMPTS:
         *   MAX_ATTEMPTS
         *
         * OUTPUT:
         *   Correct password - Continue to fingerprint.
         *   Wrong password   - WRONG PASSWORD!
         */

        /* ---- Stage 2: Password ---- */
        attempts = 0;
        c = 0;                                      /* c = password accepted */
        while (attempts < MAX_ATTEMPTS) {
            LCD_Clear();
            StrLCD("ENTER PASS:");
            LCD_SetCursor(1, 0);
            if (!Get_Input(input_pass, PASS_LEN, '*') || admin_menu_request) break;

            if (strcmp(input_pass, current_user.password) == 0) {
                Log_User(input_id, "PASSWORD VERIFIED");
                c = 1;
                break;
            }
            attempts++;
            Msg2("WRONG PASSWORD!", 0, 1000);
            Log_User(input_id, "WRONG PASSWORD");
        }

        if (admin_menu_request) continue;

        /*
         * PASSWORD FAILURE
         *
         * CONDITION:
         *   Maximum password attempts exceeded.
         *
         * PROCESS:
         *   Locks user account.
         *   Saves locked status in EEPROM.
         *   Denies door access.
         *
         * OUTPUT:
         *   ACCOUNT LOCKED!
         */

        if (!c) {                                   /* 3 wrong passwords -> lock the account */
            current_user.is_locked = 1;
            EEPROM_SaveUser((u8)user_slot, &current_user);
            Msg2("ACCOUNT LOCKED!", 0, 0);
            Log_User(input_id, "ACCOUNT LOCKED");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            continue;
        }

        /*
         * STAGE 3: FINGERPRINT AUTHENTICATION
         *
         * LCD PROMPT:
         *   PLACE FINGER...
         *
         * INPUT:
         *   Registered user's fingerprint.
         *
         * PROCESS:
         *   1. Wait for finger detection.
         *   2. Capture fingerprint image.
         *   3. Generate character file.
         *   4. Search fingerprint database.
         *   5. Compare matched ID with user's stored fp_id.
         *
         * OUTPUT:
         *   Matching fingerprint - ACCESS GRANTED.
         *   Different fingerprint - BIOMETRIC FAIL!
         */

        /* ---- Stage 3: Fingerprint ---- */
        Msg2("PLACE FINGER...", 0, 0);
        scan_ok = 0;
        c = R305_WaitFinger(FP_WAIT_MS);
        if (c == R305_OK && R305_GenerateChar(1) == R305_OK) scan_ok = 1;

        /*
         * FINGERPRINT SCAN ERROR
         *
         * CONDITIONS:
         *   Finger not detected.
         *   Sensor communication error.
         *
         * OUTPUT:
         *   NO FINGER
         *   or
         *   SCAN ERROR!
         *
         * ACTION:
         *   Access denied.
         *   Door remains locked.
         */

        if (!scan_ok) {
            Msg2(c == R305_NO_FINGER ? "NO FINGER" : "SCAN ERROR!", 0, 1500);
            Log_User(input_id, c == R305_NO_FINGER ? "FINGERPRINT TIMEOUT" : "FINGERPRINT SCAN ERROR");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            continue;
        }

        /*
         * ACCESS GRANTED
         *
         * CONDITION:
         *   Fingerprint search successful.
         *   Matched fingerprint ID equals registered user's fp_id.
         *
         * OUTPUT:
         *   ACCESS GRANTED
         *   OPENING DOOR...
         *
         * PROCESS:
         *   1. Reset fingerprint failure counter.
         *   2. Log access granted.
         *   3. Open door motor.
         *   4. Hold door for configured duration.
         *   5. Close door motor.
         */

        if (R305_SearchFinger(1, &matched_fp_id) == 0 && matched_fp_id == current_user.fp_id) {
            fp_fail[user_slot] = 0;
            Log_User(input_id, "FINGERPRINT VERIFIED");
            Log_User(input_id, "ACCESS GRANTED");

            Msg2("ACCESS GRANTED", "OPENING DOOR...", 0);
            Door_Open();
            Log_User(input_id, "DOOR OPENED");

            delay_ms(DOOR_HOLD_MS);

            Msg2("CLOSING DOOR...", 0, 0);
            if (Door_Close()) {
                Log_User(input_id, "DOOR CLOSED");
            } else {
                Msg2("DOOR NOT CLOSED", "CHECK DOOR", 2000);
                Log_User(input_id, "WARNING - DOOR NOT CLOSED");
            }

        /*
         * ACCESS DENIED
         *
         * CONDITION:
         *   Fingerprint does not match registered user.
         *
         * OUTPUT:
         *   BIOMETRIC FAIL!
         *   ACCESS DENIED
         *
         * SECURITY:
         *   Repeated fingerprint failures lock the account.
         */

        } else {
            Msg2("BIOMETRIC FAIL!", 0, 0);
            Log_User(input_id, "FINGERPRINT MISMATCH");
            Log_User(input_id, "ACCESS DENIED");
            Door_Deny();
            if (++fp_fail[user_slot] >= MAX_ATTEMPTS) {   /* repeated impostor attempts */
                current_user.is_locked = 1;
                EEPROM_SaveUser((u8)user_slot, &current_user);
                Log_User(input_id, "ACCOUNT LOCKED");
            }
        }
    }
}

