/**
 * @file auto_off.c
 * @brief Switches the light off after a period without user activity.
 */

#include "auto_off.h"
#include "rte.h"

/** @brief Number of runnable calls without user activity after which the light is switched off. */
#define AUTO_OFF_TIMEOUT_TICKS ((uint32_t)(((uint32_t)CONFIG_AUTO_OFF_TIMEOUT * 1000U) / (uint32_t)CONFIG_OS_TASK_PERIOD))

#if ((CONFIG_AUTO_OFF_TIMEOUT * 1000) / CONFIG_OS_TASK_PERIOD) < 1
#error "AUTO_OFF_TIMEOUT is shorter than one OS task period"
#endif

/** @brief Runnable calls since the last user activity while the light is on. */
static uint32_t autoOffInactiveTicks = 0U;

/**
 * @rst
 * .. impl:: User activity detection
 *    :id: SWIMPL_AO-002
 *    :implements: SWDD_AO-102, SWDD_AO-201
 *    :fulfills: REQ_40
 * @endrst
 */
static bool_t isUserActive(void)
{
    return (RteGetPowerKeyPressedEvent() == TRUE) || (RteIsKeyPressed(CONTROL_KEY_UP) == TRUE) || (RteIsKeyPressed(CONTROL_KEY_DOWN) == TRUE);
}

/**
 * @rst
 * .. impl:: Auto Off runnable
 *    :id: SWIMPL_AO-001
 *    :implements: SWDD_AO-100, SWDD_AO-101, SWDD_AO-103, SWDD_AO-200, SWDD_AO-202, SWDD_AO-203, SWDD_AO-300
 *    :fulfills: REQ_39, REQ_59
 * @endrst
 */
void autoOff(void)
{
    if (isUserActive() == TRUE)
    {
        autoOffInactiveTicks = 0U;
        RteSetAutoOffState(FALSE);
    }
    else if (RteGetPowerState() == POWER_STATE_ON)
    {
        autoOffInactiveTicks++;
        if (autoOffInactiveTicks >= AUTO_OFF_TIMEOUT_TICKS)
        {
            autoOffInactiveTicks = 0U;
            RteSetPowerState(POWER_STATE_OFF);
            RteSetAutoOffState(TRUE);
        }
    }
    else
    {
        autoOffInactiveTicks = 0U;
    }
}
