/*
 * config_store.c
 *
 * Zwei-Pages-Ping-Pong-Konfigurationsspeicher fuer STM32G0B1 (siehe Header).
 *
 * Datensatzformat v2 (72 Bytes = 9 Flash-Doppelworte), jeweils am Page-Anfang:
 *   0..63   Config-Block (cfg_data, Layout siehe Header)
 *   64..67  Sequenzzaehler (uint32 LE), hoechster gueltiger Zaehler gewinnt
 *   68..69  Magic 0xA55A (LE)
 *   70..71  CRC16-CCITT ueber Bytes 0..69 (LE)
 *
 * Altformat v1 (40 Bytes): 32 Bytes Daten, Seq @32, Magic @36, CRC @38
 * (ueber 0..37). Wird beim Laden erkannt und einmalig nach v2 migriert.
 *
 * CFG_FLASH_BASE ist fuer Host-Tests ueberschreibbar (siehe tests/):
 * dort zeigt es auf einen RAM-Puffer statt auf 0x08000000.
 */

#include "config_store.h"
#include "pin_crypto.h"
#include <string.h>

#ifndef CFG_FLASH_BASE
#include "stm32g0xx_hal.h"
#define CFG_FLASH_BASE   ((uintptr_t)0x08000000UL)
#endif

#define CFG_PAGE_A_NUM   62U
#define CFG_PAGE_B_NUM   63U
#define CFG_PAGE_SIZE    2048UL
#define CFG_PAGE_A_ADDR  (CFG_FLASH_BASE + CFG_PAGE_SIZE * CFG_PAGE_A_NUM)
#define CFG_PAGE_B_ADDR  (CFG_FLASH_BASE + CFG_PAGE_SIZE * CFG_PAGE_B_NUM)
#define CFG_MAGIC        0xA55AU
#define CFG_REC_SIZE     (CFG_SIZE + 8U)     /* 72: Daten + Seq + Magic + CRC */

/* Altformat v1 (bis FW 1.2.4) */
#define CFG_V1_SIZE      32U
#define CFG_V1_REC_SIZE  40U

uint8_t cfg_data[CFG_SIZE];

static uint8_t cur_page = 0xFF;		/* 0 = Page A, 1 = Page B, 0xFF = keine */
static uint32_t cur_seq = 0;

/* ------------------------------------------------------------------ intern */

static uint16_t crc16(const uint8_t *d, uint32_t len)
{
	uint16_t crc = 0xFFFF;
	while (len--)
	{
		crc ^= (uint16_t)((uint16_t)(*d++) << 8);
		for (uint8_t i = 0; i < 8; i++)
		{
			crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
		}
	}
	return crc;
}

static uintptr_t page_addr(uint8_t p)
{
	return p ? CFG_PAGE_B_ADDR : CFG_PAGE_A_ADDR;
}

static uint32_t rd_seq(const uint8_t *r, uint32_t off)
{
	return (uint32_t)r[off] | ((uint32_t)r[off + 1] << 8) |
	       ((uint32_t)r[off + 2] << 16) | ((uint32_t)r[off + 3] << 24);
}

/* Prueft einen v2-Datensatz (aktuelles Format). */
/* A valid legacy record stays readable without provisioning.
 * For keyed devices v3 stores the wrapped PIN after the legacy header.
 * Program the v2-compatible commit word at offset 64 last, even for v3. */
static pin_mail credentials;
static uint8_t blocked, invalid_credentials;
static uint8_t chip_uid[12];
/* v4 is a portable field-upgrade format. Its seed is stored with the
 * encrypted PIN, so a complete config dump must be treated as secret. */
static uint8_t field_seed[16];
static uint8_t field_active;

uint8_t config_pin_init(const uint8_t page[48], const uint8_t extra[16], const uint8_t uid[12])
{
    memcpy(chip_uid,uid,12);
    field_active=0;
    blocked=invalid_credentials=!pin_resolve(page, extra, uid, &credentials);
    return !blocked;
}

uint32_t config_factory_pin(void)
{
    return credentials.state == PIN_READY ? credentials.factory : UINT32_MAX;
}

uint8_t config_keyed(void) { return credentials.state == PIN_READY; }

static uint32_t user_pin(const uint8_t *d)
{
    return d[60] | ((uint32_t)d[61] << 8) | ((uint32_t)d[62] << 16);
}

static uint8_t unlock_pin(const uint8_t *r)
{
    uint8_t plain[8] = {0};
    uint8_t key[16]={0};
    uint8_t field=r[CFG_VER_OFF]==4;
    uint8_t valid=field ? pin_field_key(r+88,chip_uid,key) : config_keyed();
    uint8_t ok = valid && pin_unwrap(field ? key : credentials.kek, r+72, plain)
        && !memcmp(plain+3, "USER1", 5);
    pin_wipe(key,sizeof key);
    if (ok && field && !config_keyed()) {
        memcpy(field_seed,r+88,16);
        field_active=1;
    }
    if (ok) memcpy(cfg_data+60, plain, 3);
    pin_wipe(plain, sizeof plain);
    return ok && user_pin(cfg_data) <= 999999;
}

static uint8_t record_valid(uintptr_t addr, uint32_t *seq_out)
{
    const uint8_t *r = (const uint8_t *)addr;
    unsigned n = 64;
    if (r[CFG_VER_OFF] != 2 && r[CFG_VER_OFF] != 3 && r[CFG_VER_OFF] != 4) return 0;
    if ((r[n+4] | (r[n+5]<<8)) != CFG_MAGIC ||
        crc16(r, n+6) != (r[n+6] | (r[n+7]<<8))) return 0;
    *seq_out = rd_seq(r,n);
    return 1;
}

/* Prueft einen v1-Datensatz (32-Byte-Altformat bis FW 1.2.4). */
static uint8_t record_valid_v1(uintptr_t addr, uint32_t *seq_out)
{
	const uint8_t *r = (const uint8_t *)addr;
	uint16_t magic = (uint16_t)(r[36] | (r[37] << 8));
	if (magic != CFG_MAGIC)
	{
		return 0;
	}
	uint16_t crc = (uint16_t)(r[38] | (r[39] << 8));
	if (crc16(r, 38) != crc)
	{
		return 0;
	}
	*seq_out = rd_seq(r, 32);
	return 1;
}

static uint8_t erase_page_num(uint32_t pnum)
{
	FLASH_EraseInitTypeDef er;
	uint32_t perr = 0;
	HAL_StatusTypeDef st;

	er.TypeErase = FLASH_TYPEERASE_PAGES;
	er.Banks = FLASH_BANK_1;
	er.Page = pnum;
	er.NbPages = 1;

	HAL_FLASH_Unlock();
	st = HAL_FLASHEx_Erase(&er, &perr);
	HAL_FLASH_Lock();

	return (uint8_t)((st == HAL_OK) && (perr == 0xFFFFFFFFUL));
}

/* ------------------------------------------------------------------ API */

uint8_t config_save(void)
{
    if(blocked) return 0;
    uint8_t rec[104];
    uint8_t target = (cur_page == 0) ? 1 : 0;
    uint32_t new_seq = cur_seq + 1;
    unsigned n = 64, total = 72;
    cfg_data[CFG_VER_OFF] = CFG_LAYOUT_V;
    memcpy(rec,cfg_data,64);
    if((config_keyed() || field_active) && user_pin(cfg_data) <= 999999) {
        uint8_t plain[8] = {0,0,0,'U','S','E','R','1'};
        memcpy(plain,cfg_data+60,3);
        rec[CFG_VER_OFF] = 3;
        memset(rec+60,0xff,3);
        total = 88;
        if(config_keyed()) {
            pin_wrap(credentials.kek,plain,rec+72);
        } else {
            uint8_t key[16];
            if(!pin_field_key(field_seed,chip_uid,key)) {
                pin_wipe(plain,sizeof plain);
                return 0;
            }
            rec[CFG_VER_OFF]=4;
            memcpy(rec+88,field_seed,16);
            pin_wrap(key,plain,rec+72);
            pin_wipe(key,sizeof key);
            total=104;
        }
        pin_wipe(plain,sizeof plain);
    }
    memcpy(rec+n,&new_seq,4);
    rec[n+4] = CFG_MAGIC & 255;
    rec[n+5] = CFG_MAGIC >> 8;
    uint16_t crc = crc16(rec,n+6);
    rec[n+6] = crc & 255;
    rec[n+7] = crc >> 8;

	if (erase_page_num(target ? CFG_PAGE_B_NUM : CFG_PAGE_A_NUM) == 0)
	{
		return 0;
	}

	HAL_FLASH_Unlock();
	for (uint32_t pos = 0; pos < total; pos += 8)
	{
        uint32_t i = pos < 64 ? pos : (pos == total-8 ? 64 : pos+8);
		uint64_t dw;
		memcpy(&dw, &rec[i], 8);
		if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, page_addr(target) + i, dw) != HAL_OK)
		{
			HAL_FLASH_Lock();
			return 0;	/* alter Datensatz in der anderen Page bleibt gueltig */
		}
	}
	HAL_FLASH_Lock();

	/* Readback-Verifikation */
	if (memcmp((const void *)page_addr(target), rec, total) != 0)
	{
		return 0;
	}

	cur_page = target;
	cur_seq = new_seq;
	return 1;
}

uint8_t config_load(void)
{
	uint32_t seqA = 0, seqB = 0;
    field_active=0;
    pin_wipe(field_seed,sizeof field_seed);
    if(invalid_credentials) return 2;
    blocked = 0;

	/* 1) Aktuelles Format (v2) */
	uint8_t vA = record_valid(CFG_PAGE_A_ADDR, &seqA);
	uint8_t vB = record_valid(CFG_PAGE_B_ADDR, &seqB);

	if (vA || vB)
	{
		uint8_t use_b = (uint8_t)(vB && (!vA || ((int32_t)(seqB - seqA) > 0)));
        const uint8_t *selected = (const uint8_t *)page_addr(use_b);
        const uint8_t *other = (const uint8_t *)page_addr(!use_b);
        memcpy(cfg_data,selected,CFG_SIZE);
        cur_page = use_b;
        cur_seq = use_b ? seqB : seqA;
        if(selected[CFG_VER_OFF] >= 3 && !unlock_pin(selected)) {
            blocked = 1;
            return 2;
        }
        cfg_data[CFG_VER_OFF] = CFG_LAYOUT_V;
        /* Never rewrite a field unit merely to install the new firmware.
         * Convert a saved personal PIN only after a device key is present. */
        if((config_keyed() || field_active) && user_pin(cfg_data) <= 999999) {
            if(config_keyed() && selected[CFG_VER_OFF] != 3) {
                if(config_save()) (void)config_save();
            } else if((config_keyed() && other[CFG_VER_OFF] == 4) || (other[CFG_VER_OFF] == 2 && user_pin(other) <= 999999)) {
                (void)config_save();
            }
        }
        return 1;
	}

	/* 2) Migration v1 -> v2: Datensatz im 32-Byte-Format (FW <= 1.2.4)?
	 * Bytes 0..31 (Kalibrierung, Tankform, Adresse, ...) unveraendert
	 * uebernehmen, Namensfeld leer. config_save() schreibt in die ANDERE
	 * Page - der v1-Datensatz bleibt als Backup liegen. */
	vA = record_valid_v1(CFG_PAGE_A_ADDR, &seqA);
	vB = record_valid_v1(CFG_PAGE_B_ADDR, &seqB);

	if (vA || vB)
	{
		uint8_t use_b = (uint8_t)(vB && (!vA || ((int32_t)(seqB - seqA) > 0)));
		memset(cfg_data, 0xFF, CFG_SIZE);
		memcpy(cfg_data, (const void *)page_addr(use_b), CFG_V1_SIZE);
		cfg_data[CFG_VER_OFF] = CFG_LAYOUT_V;
		cur_page = use_b;					/* Save zielt auf die andere Page */
		cur_seq = use_b ? seqB : seqA;		/* Seq laeuft weiter */
		config_save();
		return 1;
	}

	/* 3) Migration Ur-Altformat: 32-Byte-Block ohne Header in Page 63.
	 * Nur importieren, wenn der v1-Header-Bereich (32..39) unbeschrieben
	 * ist - das schliesst einen zerschossenen v1-Datensatz aus. */
	{
		const uint8_t *legacy = (const uint8_t *)CFG_PAGE_B_ADDR;
		uint8_t has_data = 0, hdr_clean = 1;

		for (uint8_t i = 0; i < CFG_V1_SIZE; i++)
		{
			if (legacy[i] != 0xFF) { has_data = 1; break; }
		}
		for (uint8_t i = CFG_V1_SIZE; i < CFG_V1_REC_SIZE; i++)
		{
			if (legacy[i] != 0xFF) { hdr_clean = 0; break; }
		}

		if (has_data && hdr_clean)
		{
			memset(cfg_data, 0xFF, CFG_SIZE);
			memcpy(cfg_data, legacy, CFG_V1_SIZE);
			cfg_data[CFG_VER_OFF] = CFG_LAYOUT_V;
			cur_page = 0xFF;
			cur_seq = 0;
			config_save();	/* schreibt nach Page A; Altbestand in B bleibt als Backup */
			return 1;
		}
	}

	memset(cfg_data, 0xFF, CFG_SIZE);
	cfg_data[CFG_VER_OFF] = CFG_LAYOUT_V;
	cur_page = 0xFF;
	cur_seq = 0;
    for(unsigned i=0;i<104;i++) {
        if(((const uint8_t *)CFG_PAGE_A_ADDR)[i]!=0xff || ((const uint8_t *)CFG_PAGE_B_ADDR)[i]!=0xff) {
            blocked=1; /* Unknown/corrupt calibration: never overwrite it with defaults. */
            break;
        }
    }
	return 0;
}

static int nibble(char ch)
{
    if(ch>='0' && ch<='9') return ch-'0';
    if(ch>='a' && ch<='f') return ch-'a'+10;
    if(ch>='A' && ch<='F') return ch-'A'+10;
    return -1;
}

uint8_t config_set_pin(const char *args)
{
    size_t len=strlen(args);
    if(blocked || (len!=6 && len!=39)) return 0;
    uint32_t pin=0;
    for(unsigned i=0;i<6;i++) {
        if(args[i]<'0' || args[i]>'9') return 0;
        pin=10*pin+(args[i]-'0');
    }
    uint8_t seed[16]={0};
    if(len==39) {
        if(args[6]!=' ') return 0;
        for(unsigned i=0;i<16;i++) {
            int hi=nibble(args[7+2*i]),lo=nibble(args[8+2*i]);
            if(hi<0 || lo<0) return 0;
            seed[i]=(uint8_t)((hi<<4)|lo);
        }
    }
    if(!config_keyed() && !field_active && (len!=39 || credentials.state!=PIN_EMPTY)) return 0;
    uint8_t old[4], previous[16], active=field_active;
    uint8_t legacy=!active && !config_keyed() && user_pin(cfg_data)<=999999;
    memcpy(previous,field_seed,16);
    memcpy(old,cfg_data+60,4);
    if(!config_keyed() && len==39) {
        memcpy(field_seed,seed,16);
        field_active=1;
    }
    memcpy(cfg_data+60,&pin,3);
    cfg_data[CFG_SECPROV_OFF]=0xff;
    uint8_t ok=config_save();
    if(ok && legacy) {
        (void)config_save();
    }
    if(!ok) {
        memcpy(cfg_data+60,old,4);
        memcpy(field_seed,previous,16);
        field_active=active;
    }
    pin_wipe(previous,sizeof previous);
    pin_wipe(seed,sizeof seed);
    return ok;
}

uint8_t config_reset(reset_scope scope)
{
    if (blocked || (unsigned)scope > RESET_DEVELOPER) return 0;
    uint8_t previous[CFG_SIZE];
    memcpy(previous,cfg_data,CFG_SIZE);
    if (scope != RESET_COMM) {
        /* Explicit tank defaults: lazy initialization on boot would also
         * reset the NMEA instance. Leave bytes 8..16 (DAC) untouched. */
        cfg_data[17]=1;
        cfg_data[18]=100;
        for(unsigned i=0;i<11;i++) cfg_data[19+i]=(uint8_t)(10*i);
        memset(cfg_data+CFG_FILT_OFF,0xff,3);
    }
    if (scope != RESET_TANK) {
        memset(cfg_data+30,0xff,2);
        memset(cfg_data+CFG_NAME_OFF,0xff,CFG_NAME_LEN);
        memset(cfg_data+CFG_PIN_OFF,0xff,4);
    }
    if (scope == RESET_DEVELOPER) memset(cfg_data,0xff,8);
    /* One verified commit on the inactive page, even for combined resets. */
    uint8_t ok=config_save();
    if (!ok) memcpy(cfg_data,previous,CFG_SIZE);
    else if (scope != RESET_TANK) {
        field_active=0;
        pin_wipe(field_seed,sizeof field_seed);
    }
    pin_wipe(previous,sizeof previous);
    return ok;
}

uint8_t config_factory_reset(void)
{
    return config_reset(RESET_COMM);
}

void config_nmi_recover(uint32_t fail_addr)
{
	uintptr_t fa = fail_addr;
	if ((fa >= CFG_PAGE_A_ADDR) && (fa < (CFG_PAGE_B_ADDR + CFG_PAGE_SIZE)))
	{
		/* Do not erase a possibly unique calibration in an exception handler. */
		NVIC_SystemReset();
	}
}
