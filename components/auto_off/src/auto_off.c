/**
 * @file auto_off.c
 * @brief Module to switch the light off after a period without user activity.
 */

#include "auto_off.h"
#include "rte.h"

/* The timeout must be a whole number of task cycles, or the light switches off early or at once. */
#if CONFIG_OS_TASK_PERIOD <= 0
#error "CONFIG_OS_TASK_PERIOD must be greater than 0 for Auto Off."
#elif ((CONFIG_AUTO_OFF_TIMEOUT * 1000) % CONFIG_OS_TASK_PERIOD) != 0
#error "CONFIG_OS_TASK_PERIOD must divide CONFIG_AUTO_OFF_TIMEOUT * 1000 evenly."
#endif

/**
 * @brief Number of task cycles without user activity after which the light switches off.
 */
#define AUTO_OFF_TIMEOUT_TICKS (((uint32_t)CONFIG_AUTO_OFF_TIMEOUT * 1000u) / (uint32_t)CONFIG_OS_TASK_PERIOD)

/**
 * @rst
 * .. impl:: User activity detection
 *    :id: SWIMPL_AO-001
 *    :implements: SWDD_AO-102, SWDD_AO-201
 *    :fulfills: REQ_40
 * @endrst
 *
 * @brief Checks whether the user operates the light in this cycle.
 *
 * The power key counts through its event, once per press. The Up and Down keys
 * count in every cycle they are held.
 *
 * @return TRUE if the power key event is set or the Up or Down key is held, FALSE otherwise.
 */
static bool_t isUserActive(void)
{
    return (RteGetPowerKeyPressedEvent() == TRUE) ||
           (RteIsKeyPressed(CONTROL_KEY_UP) == TRUE) ||
           (RteIsKeyPressed(CONTROL_KEY_DOWN) == TRUE);
}

/**
 * @rst
 * .. impl:: Auto Off's main function
 *    :id: SWIMPL_AO-002
 *    :implements: SWDD_AO-100, SWDD_AO-101, SWDD_AO-103, SWDD_AO-104, SWDD_AO-200, SWDD_AO-202, SWDD_AO-203
 *    :fulfills: REQ_39, REQ_59
 * @endrst
 *
 * @brief Switches the light off after AUTO_OFF_TIMEOUT seconds without user activity.
 *
 * A cycle with user activity sets the timer to zero. Each later cycle without
 * activity in which the power state is ON advances it by one; when it reaches
 * the timeout, the power state is set to OFF. While the power state is OFF the
 * timer stays at zero.
 */
void autoOff(void)
{
    static uint32_t inactiveTicks = 0;
    static bool_t autoOffState = FALSE;

    if (isUserActive() == TRUE)
    {
        inactiveTicks = 0;
        autoOffState = FALSE;
    }
    else if (RteGetPowerState() == POWER_STATE_ON)
    {
        inactiveTicks++;
        if (inactiveTicks >= AUTO_OFF_TIMEOUT_TICKS)
        {
            RteSetPowerState(POWER_STATE_OFF);
            autoOffState = TRUE;
            inactiveTicks = 0;
        }
    }
    else
    {
        inactiveTicks = 0;
    }

    RteSetAutoOffState(autoOffState);
}
