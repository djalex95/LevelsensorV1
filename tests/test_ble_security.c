/* Run the actual boot synchronizer with deterministic module events. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#define CFG_SECPROV_OFF 63
#define CFG_SECPROV_MAGIC 0xb5
#define CFG_IDX_STATICPASSKEY 18
#define CFG_IDX_SECFLAGS 12
#define BLE_SECFLAGS_TARGET 11
#define BLE_PIN_LEN 6
static uint8_t cfg_data[64], ble_get_value[21], ble_get_index, ble_get_ready, ble_get_len;
static uint8_t ble_sync_step, ble_sync_tries, ble_connected, ble_boot_seen;
static uint8_t ble_set_cnf, ble_delbonds_cnf;
static uint32_t time_el, ble_sync_next;
static int saves, writes, disconnects, deletes, stale, save_error, no_reply;
static const char *target;
static void get_pin_eeprom(char *p) { strcpy(p, target); }
static void pin_wipe(void *p, size_t n) { memset(p,0,n); }
static int config_save(void) { ++saves; return !save_error; }
static void BLE_Disconnect(void) { ++disconnects; ble_connected=0; }
static void BLE_RequestState(void) { ble_boot_seen=1; }
static int BLE_RequestSetting(int idx) {
    ble_get_index=idx;
    ble_get_ready=1;
    if (idx==CFG_IDX_SECFLAGS) {
        ble_get_value[0]=BLE_SECFLAGS_TARGET;
        ble_get_len=1;
    } else {
        assert(idx==CFG_IDX_STATICPASSKEY);
        ble_get_len=6;
        memcpy(ble_get_value,writes<=stale ? "789012" : target,6);
        if (no_reply) ble_get_ready=0;
    }
    return 1;
}
static int BLE_SetSecFlags(int v) { assert(v==11); ble_set_cnf=ble_boot_seen=1; return 1; }
static int BLE_SetPasskey(char *p) {
    assert(!ble_connected && !strcmp(p,target));
    ++writes;
    ble_set_cnf=ble_boot_seen=1;
    return 1;
}
static int BLE_DeleteBonds(void) { ++deletes; ble_delbonds_cnf=1; return 1; }
static int BLE_ResetModule(void) { ble_boot_seen=1; return 1; }
#include "ble_security_sync.h"

static void boot(void) {
    ble_sync_step=1;
    secprov_sub=secprov_wait=secprov_att=secprov_mismatch=0;
    ble_sync_tries=0;
    for(int i=0;i<200 && ble_sync_step==1;i++) {
        time_el=ble_sync_next;
        security_sync_tick();
    }
    assert(ble_sync_step!=1);
}
int main(void) {
    target="123123";
    stale=1;
    ble_connected=1;
    boot();
    assert(!security_pending() && saves==1 && writes==2 && deletes==2 && disconnects==1);
    assert(!memcmp(ble_get_value,"\0\0\0\0\0\0",6));
    boot();
    assert(writes==2 && saves==1 && deletes==2);
    cfg_data[63]=255;
    target="012345";
    stale=99;
    boot();
    assert(security_pending() && saves==1 && writes==5 && ble_sync_step==3);
    no_reply=1;
    boot();
    assert(security_pending() && saves==1 && writes==6);
    no_reply=stale=0;
    save_error=1;
    boot();
    assert(security_pending() && saves==4 && writes==7);
    save_error=0;
    boot();
    assert(!security_pending() && saves==5 && writes==8);
    puts("PASS: early reconnect, stale PIN, reboot, factory override, timeout, failed save and recovery");
}
