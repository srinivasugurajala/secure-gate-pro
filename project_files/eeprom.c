#include "eeprom.h"
#include "i2c.h"
#include "delay.h"
#include <string.h>
#include <stddef.h>

/*
 * FUNCTION: i2c_eeprom_bytewrite()
 *
 * PURPOSE:
 *   Writes one byte of data into I2C EEPROM.
 *
 * INPUT:
 *   slaveAddr - EEPROM I2C slave address.
 *   wAddr     - EEPROM memory address.
 *   dat       - Data byte to be written.
 *
 * EXAMPLE:
 *   Address: 0x0010
 *   Data:    0x41
 *
 * PROCESS:
 *   1. Generate I2C START condition.
 *   2. Send slave address.
 *   3. Send memory address MSB and LSB.
 *   4. Send data byte.
 *   5. Generate STOP condition.
 *   6. Wait for internal write cycle.
 *
 * OUTPUT:
 *   Data byte stored in EEPROM.
 */

static void i2c_eeprom_bytewrite(u8 slaveAddr, u16 wAddr, u8 dat) {
    i2c_start();
    i2c_write(slaveAddr << 1);
    i2c_write((u8)((wAddr >> 8) & 0xFF));  /* address MSB */
    i2c_write((u8)(wAddr & 0xFF));         /* address LSB */
    i2c_write(dat);                        /* actual data byte */
    i2c_stop();
    delay_ms(10);   /* internal write cycle time */
}

/*
 * FUNCTION: i2c_eeprom_randomread()
 *
 * PURPOSE:
 *   Reads one byte from a specified EEPROM address.
 *
 * INPUT:
 *   slaveAddr - EEPROM I2C slave address.
 *   rAddr     - EEPROM memory address to read.
 *
 * EXAMPLE:
 *   Address: 0x0010
 *
 * PROCESS:
 *   1. Generate START condition.
 *   2. Send slave address and memory address.
 *   3. Generate RESTART condition.
 *   4. Send read command.
 *   5. Receive one byte using NACK.
 *   6. Generate STOP condition.
 *
 * OUTPUT:
 *   Returns the data byte read from EEPROM.
 */

static u8 i2c_eeprom_randomread(u8 slaveAddr, u16 rAddr) {
    u8 dat;
    i2c_start();
    i2c_write(slaveAddr << 1);
    i2c_write((u8)((rAddr >> 8) & 0xFF));  /* address MSB */
    i2c_write((u8)(rAddr & 0xFF));         /* address LSB */
    i2c_restart();
    i2c_write((slaveAddr << 1) | 1);
    dat = i2c_nack();
    i2c_stop();
    return dat;
}

/*
 * FUNCTION: EEPROM_Init()
 *
 * PURPOSE:
 *   Initializes the external EEPROM.
 *
 * INPUT:
 *   No external input.
 *
 * PROCESS:
 *   1. Clear I2C error status.
 *   2. Initialize I2C0.
 *   3. Check EEPROM communication.
 *   4. Check EEPROM header magic value.
 *   5. If not initialized, clear user active and locked flags.
 *   6. Write EEPROM magic value.
 *
 * OUTPUT:
 *   Returns 0 - Initialization successful.
 *   Returns 1 - Initialization or communication error.
 */

u8 EEPROM_Init(void) {
    u8 i, zero = 0;
    i2c_clear_error();
    I2C0_Init();                                    
    if (!i2c_probe(EEPROM_I2C_ADDR)) return 1;     
    if (i2c_eeprom_randomread(EEPROM_I2C_ADDR, EEPROM_HDR_ADDR) == EEPROM_MAGIC_VAL)
        return i2c_error ? 1 : 0;
   
    for (i = 0; i < MAX_USERS; i++) {
        i2c_eeprom_bytewrite(EEPROM_I2C_ADDR,
            (u16)(EEPROM_USERS_BASE + i * USER_REC_SIZE + offsetof(UserRecord, is_active)), zero);
        i2c_eeprom_bytewrite(EEPROM_I2C_ADDR,
            (u16)(EEPROM_USERS_BASE + i * USER_REC_SIZE + offsetof(UserRecord, is_locked)), zero);
    }
    i2c_eeprom_bytewrite(EEPROM_I2C_ADDR, EEPROM_HDR_ADDR, EEPROM_MAGIC_VAL);
    return i2c_error ? 1 : 0;
}

/*
 * FUNCTION: EEPROM_SaveUser()
 *
 * PURPOSE:
 *   Stores user information in external EEPROM.
 *
 * INPUT:
 *   index - User record slot number.
 *   user  - Pointer to UserRecord structure.
 *
 * EXAMPLE:
 *   User ID: 101
 *   Password: 1111
 *   User Slot: 0
 *
 * PROCESS:
 *   Converts user structure into bytes.
 *   Writes each byte into EEPROM.
 *
 * OUTPUT:
 *   User information stored in EEPROM.
 */

void EEPROM_SaveUser(u8 index, UserRecord *user) {
    u16 addr = EEPROM_USERS_BASE + (u16)(index * USER_REC_SIZE);
    u8 *ptr = (u8 *)user;
    u32 i;
    for (i = 0; i < sizeof(UserRecord); i++) {
        i2c_eeprom_bytewrite(EEPROM_I2C_ADDR, addr + (u16)i, ptr[i]);
    }
}

/*
 * FUNCTION: EEPROM_LoadUser()
 *
 * PURPOSE:
 *   Reads user information from EEPROM.
 *
 * INPUT:
 *   index - User record slot number.
 *   user  - Pointer to UserRecord structure.
 *
 * EXAMPLE:
 *   User Slot: 0
 *
 * PROCESS:
 *   Reads each stored byte from EEPROM.
 *   Copies the bytes into UserRecord structure.
 *
 * OUTPUT:
 *   Loaded user information.
 */

void EEPROM_LoadUser(u8 index, UserRecord *user) {
    u16 addr = EEPROM_USERS_BASE + (u16)(index * USER_REC_SIZE);
    u8 *ptr = (u8 *)user;
    u32 i;
    for (i = 0; i < sizeof(UserRecord); i++) {
        ptr[i] = i2c_eeprom_randomread(EEPROM_I2C_ADDR, addr + (u16)i);
    }
}

/*
 * FUNCTION: EEPROM_SaveAdminPass()
 *
 * PURPOSE:
 *   Saves administrator password in EEPROM.
 *
 * INPUT:
 *   pass - Pointer to administrator password.
 *
 * EXAMPLE:
 *   Admin Password: 5678
 *
 * PROCESS:
 *   Writes password bytes into EEPROM.
 *   Stores magic value to indicate valid password data.
 *
 * OUTPUT:
 *   Administrator password stored in EEPROM.
 */

void EEPROM_SaveAdminPass(cs8 *pass) {
    u32 i;
    for (i = 0; i < PASS_LEN; i++) {
        i2c_eeprom_bytewrite(EEPROM_I2C_ADDR, EEPROM_ADMIN_PASS_ADDR + (u16)i, (u8)pass[i]);
    }
    i2c_eeprom_bytewrite(EEPROM_I2C_ADDR, EEPROM_ADMIN_MAGIC_ADDR, EEPROM_MAGIC_VAL);
}

/*
 * FUNCTION: EEPROM_LoadAdminPass()
 *
 * PURPOSE:
 *   Loads administrator password from EEPROM.
 *
 * INPUT:
 *   pass_out - Buffer to store loaded password.
 *
 * PROCESS:
 *   1. Read administrator magic value.
 *   2. Check whether password is initialized.
 *   3. If not initialized, load factory default password.
 *   4. Otherwise, read password bytes from EEPROM.
 *
 * DEFAULT PASSWORD:
 *   1234
 *
 * OUTPUT:
 *   Administrator password copied into pass_out.
 */

void EEPROM_LoadAdminPass(s8 *pass_out) {
    u8 magic = i2c_eeprom_randomread(EEPROM_I2C_ADDR, EEPROM_ADMIN_MAGIC_ADDR);
    u32 i;

    if (magic != EEPROM_MAGIC_VAL) {
        /* EEPROM never initialized: fall back to factory default and store it */
        strcpy(pass_out, "1234");
        EEPROM_SaveAdminPass(pass_out);
        return;
    }

    for (i = 0; i < PASS_LEN; i++) {
        pass_out[i] = (s8)i2c_eeprom_randomread(EEPROM_I2C_ADDR, EEPROM_ADMIN_PASS_ADDR + (u16)i);
    }
}

/*
 * FUNCTION: Find_User()
 *
 * PURPOSE:
 *   Searches for a registered user in EEPROM.
 *
 * INPUT:
 *   id - User ID to search.
 *
 * EXAMPLE:
 *   User ID: 101
 *
 * PROCESS:
 *   Reads all user records.
 *   Compares active user IDs with the given ID.
 *
 * OUTPUT:
 *   Returns user slot index if found.
 *   Returns -1 if user is not found.
 */

s32 Find_User(cs8 *id) {
    UserRecord user;
    s32 i;
    for (i = 0; i < MAX_USERS; i++) {
        EEPROM_LoadUser((u8)i, &user);
        if (user.is_active && strcmp(user.user_id, id) == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * FUNCTION: Alloc_FP_ID()
 *
 * PURPOSE:
 *   Allocates an unused fingerprint ID.
 *
 * INPUT:
 *   No external input.
 *
 * PROCESS:
 *   1. Checks fingerprint IDs from 1 to MAX_USERS.
 *   2. Reads registered user records.
 *   3. Checks whether fingerprint ID is already used.
 *   4. Returns the first available ID.
 *
 * OUTPUT:
 *   Returns available fingerprint ID.
 *   Returns 0 if no ID is available.
 *
 * EXAMPLE:
 *   Available ID: 1
 *   Allocated ID: 1
 */

u8 Alloc_FP_ID(void) {
    UserRecord user;
    u8 id, i, used;
    for (id = 1; id <= MAX_USERS; id++) {
        used = 0;
        for (i = 0; i < MAX_USERS; i++) {
            EEPROM_LoadUser(i, &user);
            if (user.is_active && user.fp_id == id) { used = 1; break; }
        }
        if (!used) return id;
    }
    return 0;
}

