/* Tests sur ordinateur de tmd_safety. Rien ici ne remplace un essai sur carte. */
#include "tmd_safety.h"

#include <math.h>
#include <stdio.h>

#define GOOD 0x20u /* MD seul */

static int checks, failures;
#define CHECK(c)                                              \
    do {                                                      \
        checks++;                                             \
        if (!(c)) {                                           \
            failures++;                                       \
            printf("ECHEC %s:%d : %s\n", __func__, __LINE__, #c); \
        }                                                     \
    } while (0)

static void started(tmd_guard_t *g)
{
    tmd_guard_init(g);
    tmd_guard_supply(g, 9.0f);
    for (unsigned i = 0; i < TMD_START_GOOD_READS; i++)
        tmd_guard_start_read(g, true, GOOD);
    tmd_guard_start_end(g);
}

static void constants(void)
{
    CHECK(TMD_AS5600L_ADDRESS == 0x40);
    CHECK(TMD_AS5600L_REG_STATUS == 0x0B);
    CHECK(TMD_AS5600L_STATUS_MD == 0x20);
    CHECK(TMD_SUPPLY_MAX_V <= 12.0f * 0.8f);
}

static void off_by_default(void)
{
    tmd_guard_t g;
    tmd_guard_init(&g);
    CHECK(!tmd_guard_motor_allowed(&g));
    /* Rien lu du tout : refus. */
    tmd_guard_start_end(&g);
    CHECK(g.state == TMD_FAULT_SENSOR_SILENT);
}

static void supply(void)
{
    const float bad[] = {24.0f, 12.0f, 9.01f, 4.49f, 0.0f, -9.0f, NAN, INFINITY};
    const float good[] = {4.5f, 5.0f, 9.0f};
    tmd_guard_t g;
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        tmd_guard_init(&g);
        tmd_guard_supply(&g, bad[i]);
        CHECK(g.state == TMD_FAULT_SUPPLY);
        /* Un bon capteur ne lève pas le défaut. */
        for (int k = 0; k < 20; k++)
            tmd_guard_start_read(&g, true, GOOD);
        tmd_guard_start_end(&g);
        CHECK(g.state == TMD_FAULT_SUPPLY);
    }
    for (unsigned i = 0; i < sizeof good / sizeof good[0]; i++) {
        tmd_guard_init(&g);
        tmd_guard_supply(&g, good[i]);
        CHECK(g.state == TMD_NOT_CHECKED);
        CHECK(!tmd_guard_motor_allowed(&g));
    }
}

static void start(void)
{
    tmd_guard_t g;
    tmd_guard_init(&g);
    for (unsigned i = 1; i < TMD_START_GOOD_READS; i++) {
        tmd_guard_start_read(&g, true, GOOD);
        CHECK(!tmd_guard_motor_allowed(&g));
    }
    tmd_guard_start_read(&g, true, GOOD);
    CHECK(tmd_guard_motor_allowed(&g));
    tmd_guard_start_end(&g);
    CHECK(g.state == TMD_OK);

    /* Aimant trop faible ou trop fort, mais détecté : accepté. */
    tmd_guard_init(&g);
    for (unsigned i = 0; i < TMD_START_GOOD_READS; i++)
        tmd_guard_start_read(&g, true, i % 2 ? 0x30u : 0x28u);
    CHECK(g.state == TMD_OK);
}

static void start_refused(void)
{
    tmd_guard_t g;
    /* Capteur muet : STATUS ne compte pas, même s'il paraît bon. */
    tmd_guard_init(&g);
    for (int i = 0; i < 20; i++)
        tmd_guard_start_read(&g, false, GOOD);
    tmd_guard_start_end(&g);
    CHECK(g.state == TMD_FAULT_SENSOR_SILENT);

    /* Pas d'aimant, avec ou sans les bits ML et MH. */
    const uint8_t none[] = {0x00u, 0x08u, 0x10u, 0x18u, 0xDFu};
    for (unsigned k = 0; k < sizeof none; k++) {
        tmd_guard_init(&g);
        for (int i = 0; i < 20; i++)
            tmd_guard_start_read(&g, true, none[k]);
        tmd_guard_start_end(&g);
        CHECK(g.state == TMD_FAULT_NO_MAGNET);
    }

    /* Une lecture ratée remet le compte à zéro. */
    tmd_guard_init(&g);
    for (int i = 0; i < 20; i++)
        tmd_guard_start_read(&g, i % TMD_START_GOOD_READS != 0, GOOD);
    CHECK(!tmd_guard_motor_allowed(&g));
    tmd_guard_start_end(&g);
    CHECK(g.state == TMD_FAULT_SENSOR_SILENT);

    /* Le refus est définitif. */
    for (int i = 0; i < 20; i++)
        tmd_guard_start_read(&g, true, GOOD);
    CHECK(!tmd_guard_motor_allowed(&g));
}

static void run_bus(void)
{
    tmd_guard_t g;
    started(&g);
    CHECK(tmd_guard_motor_allowed(&g));
    /* Erreurs isolées : tolérées. */
    for (int i = 0; i < 50; i++) {
        for (unsigned k = 1; k < TMD_RUN_MAX_BUS_ERRORS; k++)
            tmd_guard_run_angle(&g, false);
        tmd_guard_run_angle(&g, true);
    }
    CHECK(tmd_guard_motor_allowed(&g));
    for (unsigned k = 1; k < TMD_RUN_MAX_BUS_ERRORS; k++)
        tmd_guard_run_angle(&g, false);
    CHECK(tmd_guard_motor_allowed(&g));
    tmd_guard_run_angle(&g, false);
    CHECK(g.state == TMD_FAULT_SENSOR_SILENT);
    /* Le retour du capteur ne relance pas le moteur. */
    tmd_guard_run_angle(&g, true);
    tmd_guard_run_status(&g, true, GOOD);
    tmd_guard_start_read(&g, true, GOOD);
    CHECK(!tmd_guard_motor_allowed(&g));

    /* Les échecs de lecture de STATUS comptent aussi. */
    started(&g);
    for (unsigned k = 0; k < TMD_RUN_MAX_BUS_ERRORS; k++)
        tmd_guard_run_status(&g, false, GOOD);
    CHECK(g.state == TMD_FAULT_SENSOR_SILENT);
}

static void run_magnet(void)
{
    tmd_guard_t g;
    started(&g);
    for (int i = 0; i < 50; i++) {
        tmd_guard_run_status(&g, true, 0x00u);
        tmd_guard_run_status(&g, true, GOOD);
    }
    CHECK(tmd_guard_motor_allowed(&g));
    for (unsigned k = 0; k < TMD_RUN_MAX_NO_MAGNET; k++) {
        CHECK(tmd_guard_motor_allowed(&g));
        tmd_guard_run_status(&g, true, 0x00u);
        /* Une lecture d'angle réussie n'efface pas l'absence d'aimant. */
        tmd_guard_run_angle(&g, true);
    }
    CHECK(g.state == TMD_FAULT_NO_MAGNET);
}

static void motor_init(void)
{
    tmd_guard_t g;
    started(&g);
    tmd_guard_motor_init_failed(&g);
    CHECK(g.state == TMD_FAULT_MOTOR_INIT);
    CHECK(!tmd_guard_motor_allowed(&g));

    /* La première cause est conservée. */
    tmd_guard_init(&g);
    tmd_guard_supply(&g, 24.0f);
    tmd_guard_motor_init_failed(&g);
    CHECK(g.state == TMD_FAULT_SUPPLY);

    /* Avant tout contrôle, la marche ne donne aucune autorisation. */
    tmd_guard_init(&g);
    tmd_guard_run_angle(&g, true);
    tmd_guard_run_status(&g, true, GOOD);
    CHECK(!tmd_guard_motor_allowed(&g));
    for (int i = 0; i < 10; i++) {
        tmd_guard_run_angle(&g, false);
        tmd_guard_run_status(&g, true, 0x00u);
    }
    CHECK(g.state == TMD_NOT_CHECKED);

    /* Après un défaut, la marche ne change plus la cause affichée. */
    tmd_guard_supply(&g, 24.0f);
    for (int i = 0; i < 10; i++) {
        tmd_guard_run_angle(&g, false);
        tmd_guard_run_status(&g, true, 0x00u);
        tmd_guard_run_status(&g, false, 0x00u);
    }
    CHECK(g.state == TMD_FAULT_SUPPLY);
}

static void texts(void)
{
    for (int s = TMD_NOT_CHECKED; s <= TMD_FAULT_MOTOR_INIT; s++)
        for (int t = s + 1; t <= TMD_FAULT_MOTOR_INIT; t++)
            CHECK(tmd_state_text((tmd_state_t)s) != tmd_state_text((tmd_state_t)t));
}

int main(void)
{
    constants();
    off_by_default();
    supply();
    start();
    start_refused();
    run_bus();
    run_magnet();
    motor_init();
    texts();
    printf("%d verifications, %d echec(s)\n", checks, failures);
    return failures != 0;
}
