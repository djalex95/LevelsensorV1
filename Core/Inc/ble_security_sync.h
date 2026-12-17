#pragma once
/* Private to main.c and the host simulation. No writes on ordinary boots.
 * Step 3 blocks BLE commands until a power cycle retries the pending change. */
/* Security changes survive interruption via the existing pending marker.
 * Do not let an early Android reconnect defer them until another boot. */
enum { CHECK_FLAGS, SET_FLAGS, SET_PIN, CLEAR_BONDS, FINAL_RESET, VERIFY_PIN, SAVE_MARKER };
static uint8_t secprov_sub, secprov_wait, secprov_att, secprov_mismatch;
static uint8_t security_pending(void)
{
    return cfg_data[CFG_SECPROV_OFF] != CFG_SECPROV_MAGIC;
}

static void security_sync_tick(void)
{
    if (!security_pending()) {
        ble_sync_step = 2;  /* schon provisioniert -> nie wieder anfassen */
    }
    else if (secprov_sub == SAVE_MARKER)
    {
        cfg_data[CFG_SECPROV_OFF] = CFG_SECPROV_MAGIC;
        if (config_save()) {
            ble_sync_step = 0; /* name sync after security */
            ble_sync_next = time_el + 20;
        } else {
            cfg_data[CFG_SECPROV_OFF] = 0xff;
            if (++secprov_att >= 3) ble_sync_step = 3;
            ble_sync_next = time_el + 2000;
        }
    }
    else if (ble_connected)
    {
        /* A pending reset invalidates this pairing. Do not serve
         * commands or wait for the user to disconnect. */
        BLE_Disconnect();
        ble_sync_next = time_el + 200;
    }
    else if (!secprov_wait)
    {
        uint8_t sent = 0;
        char pin[BLE_PIN_LEN + 1];
        switch (secprov_sub) {
        case CHECK_FLAGS: sent = BLE_RequestSetting(CFG_IDX_SECFLAGS); break;
        case SET_FLAGS: sent = BLE_SetSecFlags(BLE_SECFLAGS_TARGET); break;
        case SET_PIN:
            get_pin_eeprom(pin);
            sent = BLE_SetPasskey(pin);
            pin_wipe(pin, sizeof pin);
            break;
        case CLEAR_BONDS: sent = BLE_DeleteBonds(); break;
        case FINAL_RESET: sent = BLE_ResetModule(); break;
        case VERIFY_PIN: sent = BLE_RequestSetting(CFG_IDX_STATICPASSKEY); break;
        }
        if (!sent && ++secprov_att >= 3) ble_sync_step = 3;
        secprov_wait = sent;
        ble_sync_tries = 0;
        ble_sync_next = time_el + 50;
    }
    else
    {
        uint8_t done = 0, fail = 0;
        uint8_t next = secprov_sub + 1;
        switch (secprov_sub) {
        case CHECK_FLAGS:
            if (ble_get_ready && ble_get_index == CFG_IDX_SECFLAGS && ble_get_len == 1) {
                if (ble_get_value[0] == BLE_SECFLAGS_TARGET) next = SET_PIN;
                ble_get_ready = 0;
                done = 1;
            }
            break;
        case CLEAR_BONDS:
            done = ble_delbonds_cnf == 1;
            fail = ble_delbonds_cnf == 2;
            break;
        case FINAL_RESET: done = ble_boot_seen; break;
        case VERIFY_PIN:
            if (ble_get_ready && ble_get_index == CFG_IDX_STATICPASSKEY) {
                char expected[BLE_PIN_LEN + 1];
                get_pin_eeprom(expected);
                uint8_t match = ble_get_len == BLE_PIN_LEN &&
                    !memcmp(ble_get_value, expected, BLE_PIN_LEN);
                pin_wipe(expected, sizeof expected);
                pin_wipe(ble_get_value, ble_get_len);
                ble_get_ready = 0;
                if (match) {
                    done = 1;
                } else if (++secprov_mismatch < 3) {
                    /* A SET confirmation alone is insufficient. */
                    next = SET_PIN;
                    done = 1;
                } else {
                    ble_sync_step = 3;
                    return;
                }
            }
            break;
        default:
            done = ble_set_cnf == 1 && ble_boot_seen;
            fail = ble_set_cnf == 2;
        }
        ble_sync_next = time_el + 100;
        if (done) {
            secprov_sub = next;
            secprov_wait = secprov_att = ble_sync_tries = 0;
            ble_sync_next = time_el + 20;
        } else if (fail || ++ble_sync_tries >= 30) {
            secprov_wait = ble_sync_tries = 0;
            if (++secprov_att >= 3) {
                /* No GET support: explicitly set security flags.
                 * Bound writes on permanent faults until power cycle. */
                if (secprov_sub == CHECK_FLAGS) {
                    secprov_sub = SET_FLAGS;
                    secprov_att = 0;
                } else {
                    ble_sync_step = 3; /* blocked, persistent retry on boot */
                }
            }
            ble_sync_next = time_el + 300;
        } else if (secprov_sub != VERIFY_PIN && secprov_sub != CHECK_FLAGS && secprov_sub != CLEAR_BONDS &&
                   !ble_boot_seen && ble_sync_tries >= 20) {
            BLE_RequestState();
        }
    }
}
