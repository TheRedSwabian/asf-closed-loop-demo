/**
 * @file auto_off.c
 * @brief Switches the light off after a period without user operation.
 */

#include "auto_off.h"
#include "rte.h"

#if !defined(CONFIG_OS_TASK_PERIOD) || (CONFIG_OS_TASK_PERIOD <= 0)
#error "Auto Off needs CONFIG_OS_TASK_PERIOD greater than 0 ms."
#endif

#if (CONFIG_AUTO_OFF_TIMEOUT * 1000) < CONFIG_OS_TASK_PERIOD
#error "Auto Off needs CONFIG_AUTO_OFF_TIMEOUT to last at least one task period."
#endif

/** @brief Number of task cycles without user operation after which the light switches off. */
#define AUTO_OFF_TIMEOUT_TICKS ((uint32_t)(((uint32_t)CONFIG_AUTO_OFF_TIMEOUT * 1000u) / (uint32_t)CONFIG_OS_TASK_PERIOD))

/** @brief Task cycles the light has been on without user operation. */
static uint32_t inactiveTicks = 0u;

/**
 * @rst
 * .. impl:: User operation detection
 *    :id: SWIMPL_AO-001
 *    :implements: SWDD_AO-103
 *    :fulfills: REQ_40
 * @endrst
 */
static bool_t isUserOperating(void)
{
    bool_t operating = FALSE;
    const bool_t powerKeyPressedEvent = RteGetPowerKeyPressedEvent();
    const bool_t upPressed = RteIsKeyPressed(CONTROL_KEY_UP);
    const bool_t downPressed = RteIsKeyPressed(CONTROL_KEY_DOWN);

    if ((powerKeyPressedEvent == TRUE) || (upPressed == TRUE) || (downPressed == TRUE))
    {
        operating = TRUE;
    }
    return operating;
}

/**
 * @rst
 * .. impl:: Auto Off's main runnable
 *    :id: SWIMPL_AO-002
 *    :implements: SWDD_AO-100, SWDD_AO-101, SWDD_AO-102, SWDD_AO-103, SWDD_AO-104, SWDD_AO-200
 *    :fulfills: REQ_39, REQ_59
 * @endrst
 */
void autoOff(void)
{
    if (isUserOperating() == TRUE)
    {
        inactiveTicks = 0u;
        RteSetAutoOffState(FALSE);
    }
    else if (RteGetPowerState() == POWER_STATE_ON)
    {
        inactiveTicks++;
        if (inactiveTicks >= AUTO_OFF_TIMEOUT_TICKS)
        {
            inactiveTicks = 0u;
            RteSetPowerState(POWER_STATE_OFF);
            RteSetAutoOffState(TRUE);
        }
    }
    else
    {
        inactiveTicks = 0u;
    }
}
