/* MTR Tiny MD : logique de sécurité. NON TESTÉ SUR CARTE. Voir tmd_safety.h. */
#include "tmd_safety.h"

static bool is_fault(const tmd_guard_t *g)
{
    return g->state != TMD_NOT_CHECKED && g->state != TMD_OK;
}

static bool magnet_seen(uint8_t status)
{
    return (status & TMD_AS5600L_STATUS_MD) != 0u;
}

void tmd_guard_init(tmd_guard_t *g)
{
    g->state = TMD_NOT_CHECKED;
    g->start_cause = TMD_FAULT_SENSOR_SILENT;
    g->good_reads = 0u;
    g->bus_errors = 0u;
    g->no_magnet = 0u;
}

void tmd_guard_supply(tmd_guard_t *g, float declared_v)
{
    if (is_fault(g))
        return;
    /* Écrit ainsi pour qu'un NaN soit refusé. */
    if (!(declared_v >= TMD_SUPPLY_MIN_V && declared_v <= TMD_SUPPLY_MAX_V))
        g->state = TMD_FAULT_SUPPLY;
}

void tmd_guard_start_read(tmd_guard_t *g, bool bus_ok, uint8_t status)
{
    if (g->state != TMD_NOT_CHECKED)
        return;
    if (!bus_ok || !magnet_seen(status)) {
        g->good_reads = 0u;
        g->start_cause = bus_ok ? TMD_FAULT_NO_MAGNET : TMD_FAULT_SENSOR_SILENT;
        return;
    }
    if (++g->good_reads >= TMD_START_GOOD_READS)
        g->state = TMD_OK;
}

void tmd_guard_start_end(tmd_guard_t *g)
{
    if (g->state == TMD_NOT_CHECKED)
        g->state = g->start_cause;
}

static void count_bus(tmd_guard_t *g, bool bus_ok)
{
    if (bus_ok) {
        g->bus_errors = 0u;
        return;
    }
    if (++g->bus_errors >= TMD_RUN_MAX_BUS_ERRORS)
        g->state = TMD_FAULT_SENSOR_SILENT;
}

void tmd_guard_run_angle(tmd_guard_t *g, bool bus_ok)
{
    if (g->state == TMD_OK)
        count_bus(g, bus_ok);
}

void tmd_guard_run_status(tmd_guard_t *g, bool bus_ok, uint8_t status)
{
    if (g->state != TMD_OK)
        return;
    count_bus(g, bus_ok);
    if (!bus_ok)
        return;
    if (magnet_seen(status)) {
        g->no_magnet = 0u;
        return;
    }
    if (++g->no_magnet >= TMD_RUN_MAX_NO_MAGNET)
        g->state = TMD_FAULT_NO_MAGNET;
}

void tmd_guard_motor_init_failed(tmd_guard_t *g)
{
    if (!is_fault(g))
        g->state = TMD_FAULT_MOTOR_INIT;
}

bool tmd_guard_motor_allowed(const tmd_guard_t *g)
{
    return g->state == TMD_OK;
}

const char *tmd_state_text(tmd_state_t state)
{
    switch (state) {
    case TMD_NOT_CHECKED:
        return "sensor not checked yet";
    case TMD_OK:
        return "OK";
    case TMD_FAULT_SUPPLY:
        return "declared supply voltage outside the limits of this board revision";
    case TMD_FAULT_SENSOR_SILENT:
        return "AS5600L does not answer reliably at I2C address 0x40";
    case TMD_FAULT_NO_MAGNET:
        return "AS5600L answers but detects no magnet";
    case TMD_FAULT_MOTOR_INIT:
        return "motor init or sensor alignment failed";
    }
    return "unknown state";
}
