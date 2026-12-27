/*
 * MTR Tiny MD : logique de sécurité au démarrage et en marche.
 * NON TESTÉ SUR CARTE.
 *
 * Module pur (C99, aucun appel Arduino) : il décide, main.cpp agit.
 * Tests sur ordinateur : sh test/host/run.sh
 */
#ifndef TMD_SAFETY_H
#define TMD_SAFETY_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* AS5600L : adresse par défaut 0x40 (fiche AS5600L, 8.2 p. 13 et 9.9 p. 25).
 * L'AS5600 sans L répond à 0x36. */
#define TMD_AS5600L_ADDRESS 0x40u
/* Registre STATUS (table 13 p. 20) et bit MD « aimant détecté » (table 15 p. 21).
 * Octet STATUS : bit 5 = MD, bit 4 = ML (aimant faible), bit 3 = MH (aimant fort). */
#define TMD_AS5600L_REG_STATUS 0x0Bu
#define TMD_AS5600L_STATUS_MD 0x20u

/* Tension maximale admise sur ALIM pour la révision 1.2.2 de la carte.
 * Q1 (AO3401A) a sa grille à la masse et sa source sur ALIM : |VGS| = ALIM,
 * pour un maximum absolu de 12 V (fiche AOS rév. 3.1, p. 1). 9 V laisse 25 % de
 * marge. Voir Docs/protection-entree-Q1.md avant de changer cette valeur. */
#define TMD_SUPPLY_MAX_V 9.0f
/* Minimum de fonctionnement du DRV8316R (VM, fiche TI). */
#define TMD_SUPPLY_MIN_V 4.5f

/* Lectures valides consécutives exigées avant d'autoriser le moteur. */
#define TMD_START_GOOD_READS 5u
/* Échecs consécutifs qui coupent le moteur en marche. */
#define TMD_RUN_MAX_BUS_ERRORS 3u
#define TMD_RUN_MAX_NO_MAGNET 2u

typedef enum {
    TMD_NOT_CHECKED = 0, /* état initial : moteur interdit */
    TMD_OK,
    TMD_FAULT_SUPPLY,        /* tension déclarée hors limites */
    TMD_FAULT_SENSOR_SILENT, /* pas de réponse à l'adresse du capteur */
    TMD_FAULT_NO_MAGNET,     /* le capteur répond, mais ne voit pas d'aimant */
    TMD_FAULT_MOTOR_INIT     /* échec de l'initialisation ou de l'alignement */
} tmd_state_t;

typedef struct {
    tmd_state_t state;
    tmd_state_t start_cause; /* défaut retenu si le démarrage échoue */
    uint8_t good_reads;
    uint8_t bus_errors;
    uint8_t no_magnet;
} tmd_guard_t;

void tmd_guard_init(tmd_guard_t *g);

/* Vérifie la tension déclarée au pilote. Un NaN est refusé. */
void tmd_guard_supply(tmd_guard_t *g, float declared_v);

/* Démarrage : une lecture de STATUS. bus_ok = le capteur a répondu.
 * L'autorisation demande TMD_START_GOOD_READS lectures valides de suite. */
void tmd_guard_start_read(tmd_guard_t *g, bool bus_ok, uint8_t status);

/* Fin de la fenêtre de démarrage : sans autorisation, la cause est mémorisée. */
void tmd_guard_start_end(tmd_guard_t *g);

/* En marche : résultat d'une lecture d'angle, puis d'une lecture de STATUS. */
void tmd_guard_run_angle(tmd_guard_t *g, bool bus_ok);
void tmd_guard_run_status(tmd_guard_t *g, bool bus_ok, uint8_t status);

void tmd_guard_motor_init_failed(tmd_guard_t *g);

/* Vrai seulement dans l'état TMD_OK. Un défaut reste mémorisé jusqu'au reset. */
bool tmd_guard_motor_allowed(const tmd_guard_t *g);

const char *tmd_state_text(tmd_state_t state);

#ifdef __cplusplus
}
#endif

#endif
