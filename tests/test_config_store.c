/*
 * Host-Test fuer den Config-Store (config_store.c) - laeuft auf dem PC,
 * kein Target noetig:
 *
 *     gcc -std=gnu11 -Wall -Wextra -o test_config_store tests/test_config_store.c
 *     ./test_config_store
 *
 * Der Flash wird durch einen RAM-Puffer ersetzt (CFG_FLASH_BASE-Hook in
 * config_store.c), die HAL-Flash-Funktionen durch Mocks mit NOR-Semantik
 * (Programmieren kann Bits nur loeschen). Getestet wird vor allem die
 * Migration v1 -> v2: Kalibrierung und alle Einstellungen muessen ein
 * Firmware-Update ueberleben.
 */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---------------- Flash-Attrappe + HAL-Mock ---------------- */

static uint8_t mock_flash[64 * 2048];   /* Pages 0..63 (nur 62/63 genutzt) */

#define CFG_FLASH_BASE ((uintptr_t)mock_flash)

typedef enum { HAL_OK = 0, HAL_ERROR = 1 } HAL_StatusTypeDef;

typedef struct {
	uint32_t TypeErase;
	uint32_t Banks;
	uint32_t Page;
	uint32_t NbPages;
} FLASH_EraseInitTypeDef;

#define FLASH_TYPEERASE_PAGES        0U
#define FLASH_BANK_1                 1U
#define FLASH_TYPEPROGRAM_DOUBLEWORD 0U

static int fail_after=-1;
static int unlock_cnt = 0;

static void HAL_FLASH_Unlock(void) { unlock_cnt++; }
static void HAL_FLASH_Lock(void)   { unlock_cnt--; }

static HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *er, uint32_t *perr)
{
	assert(unlock_cnt > 0);              /* Erase nur bei entsperrtem Flash */
	for (uint32_t p = 0; p < er->NbPages; p++)
	{
		memset(mock_flash + (er->Page + p) * 2048UL, 0xFF, 2048);
	}
	*perr = 0xFFFFFFFFUL;
	return HAL_OK;
}

static HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uintptr_t addr, uint64_t data)
{
	(void)type;
	if(fail_after==0) return HAL_ERROR;
	if(fail_after>0) fail_after--;
	assert(unlock_cnt > 0);
	assert((addr % 8) == 0);             /* Doppelwort-Ausrichtung */
	uint8_t *dst = (uint8_t *)addr;
	const uint8_t *src = (const uint8_t *)&data;
	for (int i = 0; i < 8; i++)
	{
		dst[i] &= src[i];                /* NOR-Semantik: nur 1 -> 0 moeglich */
	}
	return HAL_OK;
}

static void NVIC_SystemReset(void) { }

/* Zu testenden Code direkt einbinden (nutzt die Mocks oben) */
#include "../Core/Src/config_store.c"

/* ---------------- Hilfsfunktionen ---------------- */

#define PAGE_A (mock_flash + 62UL * 2048)
#define PAGE_B (mock_flash + 63UL * 2048)

static void flash_blank(void)
{
	memset(mock_flash, 0xFF, sizeof(mock_flash));
	cur_page = 0xFF;                     /* "Neustart" der Firmware simulieren */
	cur_seq = 0;
}

/* Baut einen gueltigen v1-Datensatz (40 Byte, altes Format) in 'dst'. */
static void write_v1_record(uint8_t *dst, const uint8_t *data32, uint32_t seq)
{
	uint8_t rec[40];
	memcpy(rec, data32, 32);
	rec[32] = (uint8_t)(seq & 0xFF);
	rec[33] = (uint8_t)((seq >> 8) & 0xFF);
	rec[34] = (uint8_t)((seq >> 16) & 0xFF);
	rec[35] = (uint8_t)((seq >> 24) & 0xFF);
	rec[36] = (uint8_t)(CFG_MAGIC & 0xFF);
	rec[37] = (uint8_t)(CFG_MAGIC >> 8);
	uint16_t c = crc16(rec, 38);
	rec[38] = (uint8_t)(c & 0xFF);
	rec[39] = (uint8_t)(c >> 8);
	memcpy(dst, rec, 40);
}

/* Beispieldaten wie auf einem echten, kalibrierten Sensor */
static void sample_v1_data(uint8_t *d)
{
	memset(d, 0xFF, 32);
	d[0] = 0x00;                         /* kalibriert                        */
	d[1] = 0x78; d[2] = 0x56; d[3] = 0x34; d[4] = 0x12;   /* max_val LE      */
	d[8] = 0x00;                         /* DAC-Kalibrierung vorhanden        */
	d[17] = 1;                           /* Fluidtyp Wasser                   */
	d[18] = 150;                         /* 150 L                             */
	for (int i = 0; i < 11; i++) d[19 + i] = (uint8_t)(i * 10);
	d[30] = 0x23;                        /* Quelladresse                      */
	d[31] = 2;                           /* Instanz                           */
}

static int tests = 0, failed = 0;
#define CHECK(cond) do { tests++; if (!(cond)) { failed++; \
	printf("FEHLER Zeile %d: %s\n", __LINE__, #cond); } } while (0)

/* ---------------- Testfaelle ---------------- */

int main(void)
{
	uint8_t v1[32];
	uint32_t seq;

	/* 1) Leerer Flash: nichts zu laden, Defaults */
	flash_blank();
	CHECK(config_load() == 0);
	CHECK(cfg_data[0] == 0xFF);
	CHECK(cfg_data[CFG_VER_OFF] == CFG_LAYOUT_V);

	/* 2) v2-Roundtrip: speichern, "Neustart", laden */
	flash_blank();
	config_load();
	cfg_data[0] = 0x00;
	cfg_data[1] = 0xAA;
	memcpy(&cfg_data[CFG_NAME_OFF], "Frischwasser Bug\0", 17);
	CHECK(config_save() == 1);
	uint8_t before[CFG_SIZE];
	memcpy(before, cfg_data, CFG_SIZE);
	memset(cfg_data, 0, CFG_SIZE);
	cur_page = 0xFF; cur_seq = 0;        /* Neustart */
	CHECK(config_load() == 1);
	CHECK(memcmp(cfg_data, before, CFG_SIZE) == 0);

	/* 3) Kernfall - Migration v1 -> v2 (Firmware-Update):
	 *    Kalibrierung und alle Einstellungen muessen erhalten bleiben. */
	flash_blank();
	sample_v1_data(v1);
	write_v1_record(PAGE_A, v1, 5);
	CHECK(config_load() == 1);
	CHECK(memcmp(cfg_data, v1, 32) == 0);            /* Bytes 0..31 unveraendert  */
	CHECK(cfg_data[CFG_VER_OFF] == CFG_LAYOUT_V);    /* Versionsbyte gesetzt      */
	CHECK(cfg_data[CFG_NAME_OFF] == 0xFF);           /* Name noch leer            */
	CHECK(record_valid((uintptr_t)PAGE_B, &seq) == 1);   /* v2 in der ANDEREN Page */
	CHECK(seq == 6);                                 /* Sequenz laeuft weiter     */
	CHECK(record_valid_v1((uintptr_t)PAGE_A, &seq) == 1);/* v1-Backup unangetastet */
	/* ... und nach einem weiteren Neustart wird direkt v2 geladen: */
	memset(cfg_data, 0, CFG_SIZE);
	cur_page = 0xFF; cur_seq = 0;
	CHECK(config_load() == 1);
	CHECK(memcmp(cfg_data, v1, 32) == 0);

	/* 4) Zwei gueltige v2-Datensaetze: hoehere Sequenz gewinnt (auch bei Wrap) */
	flash_blank();
	config_load();
	cfg_data[1] = 0x11;
	CHECK(config_save() == 1);           /* seq 1 -> Page A */
	cfg_data[1] = 0x22;
	CHECK(config_save() == 1);           /* seq 2 -> Page B */
	cur_page = 0xFF; cur_seq = 0;
	CHECK(config_load() == 1);
	CHECK(cfg_data[1] == 0x22);
	/* Wrap: 0xFFFFFFFF in A, 0 in B -> B ist neuer */
	flash_blank();
	sample_v1_data(v1);
	{
		uint8_t recA[CFG_REC_SIZE], recB[CFG_REC_SIZE];
		memset(recA, 0xFF, sizeof(recA)); memset(recB, 0xFF, sizeof(recB));
		recA[1] = 0xA1; recB[1] = 0xB2;
		recA[CFG_VER_OFF] = 2; recB[CFG_VER_OFF] = 2;
		uint32_t sA = 0xFFFFFFFFUL, sB = 0;
		memcpy(&recA[CFG_SIZE], &sA, 4); memcpy(&recB[CFG_SIZE], &sB, 4);
		recA[CFG_SIZE+4] = 0x5A; recA[CFG_SIZE+5] = 0xA5;
		recB[CFG_SIZE+4] = 0x5A; recB[CFG_SIZE+5] = 0xA5;
		uint16_t cA = crc16(recA, CFG_SIZE+6), cB = crc16(recB, CFG_SIZE+6);
		memcpy(&recA[CFG_SIZE+6], &cA, 2); memcpy(&recB[CFG_SIZE+6], &cB, 2);
		memcpy(PAGE_A, recA, CFG_REC_SIZE); memcpy(PAGE_B, recB, CFG_REC_SIZE);
	}
	cur_page = 0xFF; cur_seq = 0;
	CHECK(config_load() == 1);
	CHECK(cfg_data[1] == 0xB2);

	/* 5) Ur-Altformat (nackte 32 Byte in Page 63) wird weiterhin migriert */
	flash_blank();
	sample_v1_data(v1);
	memcpy(PAGE_B, v1, 32);
	CHECK(config_load() == 1);
	CHECK(memcmp(cfg_data, v1, 32) == 0);
	CHECK(record_valid((uintptr_t)PAGE_A, &seq) == 1);   /* v2 nach Page A */

	/* 6) Kaputte CRC (v2 und v1) wird ignoriert */
	flash_blank();
	sample_v1_data(v1);
	write_v1_record(PAGE_A, v1, 7);
	PAGE_A[3] ^= 0x01;                   /* Datenbyte kippen -> CRC falsch */
	CHECK(config_load() == 0);
	CHECK(cfg_data[0] == 0xFF);

	/* Factory reset, PIN provisioning and loss of power must preserve bytes 0..29. */
	flash_blank();
	config_load();
	uint8_t cal[30], empty[48], uid[12];
	memset(empty,255,sizeof empty);
	for(unsigned i=0;i<30;i++) cal[i]=(uint8_t)(3*i+1);
	for(unsigned i=0;i<12;i++) uid[i]=(uint8_t)i;
	cal[0]=cal[8]=0;
	cal[7]=CFG_FIELD_MAGIC;
	memcpy(cfg_data,cal,30);
	cfg_data[63]=CFG_SECPROV_MAGIC;
	CHECK(config_save()==1);
	uint8_t saved[4096];
	memcpy(saved,PAGE_A,4096);
	CHECK(config_pin_init(empty,empty,uid));
	CHECK(config_load()==1 && config_factory_pin()==UINT32_MAX && !config_keyed());
	CHECK(memcmp(saved,PAGE_A,4096)==0 && cfg_data[63]==CFG_SECPROV_MAGIC);
	uint8_t key[48]={'C','P','K','1'};
	memcpy(key+4,uid,12);
	for(unsigned i=0;i<16;i++) key[16+i]=(uint8_t)i;
	const uint8_t wrapped[]={0x5d,0xe7,0x05,0x6d,0x5d,0x63,0x54,0x60,0x3d,0x14,0x81,0x15,0x51,0xe1,0xea,0x89};
	memcpy(key+32,wrapped,16);
    /* Reset scopes, with a specific DAC, personal PIN, filter and instance. */
    cfg_data[30]=42; cfg_data[31]=9;
    memcpy(cfg_data+33,"Probe",6);
    cfg_data[57]=85; cfg_data[59]=CFG_FIELD_MAGIC;
    CHECK(config_set_pin("000007 00112233445566778899aabbccddeeff"));
    uint8_t reset_before[64], snapshot[4096];
    memcpy(reset_before,cfg_data,64); memcpy(snapshot,PAGE_A,4096);
    CHECK(!config_reset((reset_scope)99));
    for (int scope=RESET_COMM;scope<=RESET_DEVELOPER;scope++) {
        for(int stop=0;stop<(scope==RESET_TANK ? 13 : 9);stop++) {
            memcpy(PAGE_A,snapshot,4096);
            CHECK(config_load()==1);
            fail_after=stop;
            CHECK(!config_reset((reset_scope)scope) && !memcmp(cfg_data,reset_before,64));
            fail_after=-1;
            CHECK(config_load()==1 && !memcmp(cfg_data,reset_before,64));
        }
        memcpy(PAGE_A,snapshot,4096);
        CHECK(config_load()==1 && config_reset((reset_scope)scope));
        CHECK(config_pin_init(empty,empty,uid) && config_load()==1);
        CHECK(!memcmp(cfg_data+8,reset_before+8,9));
        CHECK(!memcmp(cfg_data,scope==RESET_DEVELOPER ? empty : reset_before,8));
        if(scope==RESET_TANK) {
            CHECK(!memcmp(cfg_data+30,reset_before+30,27) && !memcmp(cfg_data+60,reset_before+60,4));
            CHECK(user_pin(cfg_data)==7 && field_active);
        } else {
            CHECK(!memcmp(cfg_data+30,empty,2) && !memcmp(cfg_data+33,empty,24));
            CHECK(!memcmp(cfg_data+60,empty,4) && !field_active);
        }
        if(scope!=RESET_COMM) {
            CHECK(cfg_data[17]==1 && cfg_data[18]==100 && cfg_data[59]==255);
            for(unsigned i=0;i<11;i++) CHECK(cfg_data[19+i]==i*10);
        } else CHECK(!memcmp(cfg_data+17,reset_before+17,13) && !memcmp(cfg_data+57,reset_before+57,3));
    }
    memcpy(PAGE_A,saved,4096);
    CHECK(config_load()==1);
    /* Field unit, BLE only. Simulate every failed doubleword including commit. */
    const char *args="000007 00112233445566778899aabbccddeeff";
    CHECK(!config_set_pin("000007"));
    CHECK(!config_set_pin("00000X 00112233445566778899aabbccddeeff"));
    CHECK(!config_set_pin("000007 00112233445566778899aabbccddeefZ"));
    CHECK(!config_set_pin("000007 00000000000000000000000000000000"));
    CHECK(memcmp(saved,PAGE_A,4096)==0);
    for(int stop=0;stop<13;stop++){
        fail_after=stop;
        CHECK(!config_set_pin(args));
        fail_after=-1;
        CHECK(config_pin_init(empty,empty,uid) && config_load()==1);
        CHECK(!field_active && user_pin(cfg_data)==0xffffff && !memcmp(cal,cfg_data,30));
    }
    CHECK(config_set_pin(args));
    CHECK(PAGE_B[32]==4 && user_pin(PAGE_B)==0xffffff);
    CHECK(config_pin_init(empty,empty,uid) && config_load()==1);
    CHECK(user_pin(cfg_data)==7 && field_active && !memcmp(cal,cfg_data,30));
    CHECK(config_save() && PAGE_A[32]==4 && user_pin(PAGE_A)==0xffffff);
    for(int stop=0;stop<13;stop++) {
        fail_after=stop;
        CHECK(!config_set_pin("654321 fedcba9876543210fedcba9876543210"));
        fail_after=-1;
        CHECK(config_pin_init(empty,empty,uid) && config_load()==1);
        CHECK(user_pin(cfg_data)==7 && !memcmp(cal,cfg_data,30));
    }
    CHECK(config_set_pin("654321 fedcba9876543210fedcba9876543210"));
    CHECK(config_load()==1 && user_pin(cfg_data)==654321);
    uid[0]^=1;
    CHECK(config_pin_init(empty,empty,uid) && config_load()==2 && !config_save());
    uid[0]^=1;
    CHECK(config_pin_init(empty,empty,uid) && config_load()==1);
    PAGE_B[88]^=1;
    CHECK(config_load()==2 && !config_set_pin(args));
    PAGE_B[88]^=1;
    CHECK(config_load()==1 && config_factory_reset());
    CHECK(config_load()==1 && !field_active && user_pin(cfg_data)==0xffffff);
    CHECK(!memcmp(cal,cfg_data,30) && config_factory_pin()==UINT32_MAX);
    CHECK(config_set_pin(args));
    CHECK(config_pin_init(key,empty,uid) && config_load()==1);
    CHECK(user_pin(cfg_data)==7 && PAGE_A[32]==3 && PAGE_B[32]==3);
    CHECK(config_set_pin(args) && config_load()==1 && config_factory_pin()==123);
    CHECK(config_set_pin("004321") && config_load()==1 && user_pin(cfg_data)==4321);
    CHECK(!memcmp(cal,cfg_data,30));
    memcpy(PAGE_A,saved,4096);
    CHECK(config_pin_init(empty,empty,uid) && config_load()==1);
	/* Legacy personal PIN. */
	cfg_data[60]=7; cfg_data[61]=0; cfg_data[62]=0;
	CHECK(config_save());
	CHECK(config_pin_init(key,empty,uid) && config_keyed() && config_factory_pin()==123);
	CHECK(config_load()==1 && user_pin(cfg_data)==7 && memcmp(cal,cfg_data,30)==0);
	CHECK(PAGE_A[32]==3 && PAGE_B[32]==3 && user_pin(PAGE_A)==0xffffff && user_pin(PAGE_B)==0xffffff);
	/* A 2.2.1 reader can still validate both calibration records. */
    CHECK(crc16(PAGE_A,70)==(PAGE_A[70] | (PAGE_A[71]<<8)));
    CHECK(crc16(PAGE_B,70)==(PAGE_B[70] | (PAGE_B[71]<<8)));
    CHECK(memcmp(PAGE_A,cal,30)==0 && memcmp(PAGE_B,cal,30)==0);
    memcpy(saved,PAGE_A,4096);
    /* A damaged committed PIN cannot silently enable the factory PIN. */
    PAGE_A[72]^=1; PAGE_B[72]^=1;
    CHECK(config_load()==2 && !config_save());
	for(int stop=0;stop<11;stop++){
		memcpy(PAGE_A,saved,4096);
		CHECK(config_load()==1);
		cfg_data[60]=99;
		fail_after=stop;
		CHECK(!config_save());
		fail_after=-1;
		CHECK(config_load()==1 && user_pin(cfg_data)==7 && memcmp(cal,cfg_data,30)==0);
	}
	fail_after=2;
	CHECK(!config_factory_reset());
	fail_after=-1;
	CHECK(config_load()==1 && user_pin(cfg_data)==7 && memcmp(cal,cfg_data,30)==0);
	CHECK(config_factory_reset());
	CHECK(config_load()==1 && memcmp(cal,cfg_data,30)==0 && user_pin(cfg_data)==0xffffff);
	CHECK(cfg_data[63]==0xff && config_factory_pin()==123);
	memcpy(PAGE_A,saved,4096);
	CHECK(config_pin_init(empty,empty,uid));
	CHECK(config_load()==2 && !config_save());
	CHECK(memcmp(saved,PAGE_A,4096)==0);
	key[32]^=1;
	CHECK(!config_pin_init(key,empty,uid));
	/* 8) Flash immer wieder gesperrt (Lock/Unlock ausgeglichen) */
	CHECK(unlock_cnt == 0);

	printf("%d Tests, %d Fehler\n", tests, failed);
	return failed ? 1 : 0;
}
