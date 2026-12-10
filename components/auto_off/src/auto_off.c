/**
 * @file auto_off.c
 * @brief Switches the light off after a period without user operation.
 */

#include "auto_off.h"
#include "rte.h"

#define MILLISECONDS_PER_SECOND 1000u

/**
 * @rst
 * .. impl:: Timeout in task cycles
 *    :id: SWIMPL_AO-001
 *    :implements: SWDD_AO-104
 * @endrst
 *
 * @brief Converts the timeout into a number of task cycles, rounded up.
 *
 * @param timeoutSeconds The timeout in seconds.
 * @param taskPeriodMs The period of the OS task in milliseconds.
 * @return The number of task cycles that last at least the timeout.
 */
SPLE_TESTABLE_STATIC uint32_t calculateTimeoutTicks(uint32_t timeoutSeconds, uint32_t taskPeriodMs)
{
    return ((timeoutSeconds * MILLISECONDS_PER_SECOND) + taskPeriodMs - 1u) / taskPeriodMs;
}

/**
 * @rst
 * .. impl:: User operation
 *    :id: SWIMPL_AO-002
 *    :implements: SWDD_AO-102, SWDD_AO-201
 *    :fulfills: REQ_40
 * @endrst
 *
 * @brief Tells whether the user operated the light in this cycle.
 *
 * @return TRUE if the power key was pressed or Up or Down is held, FALSE otherwise.
 */
static bool_t isUserOperation(void)
{
    return (RteGetPowerKeyPressedEvent() == TRUE) || (RteIsKeyPressed(CONTROL_KEY_UP) == TRUE) || (RteIsKeyPressed(CONTROL_KEY_DOWN) == TRUE);
}

/**
 * @rst
 * .. impl:: Auto Off's main function
 *    :id: SWIMPL_AO-003
 *    :implements: SWDD_AO-100, SWDD_AO-101, SWDD_AO-102, SWDD_AO-103, SWDD_AO-200, SWDD_AO-202, SWDD_AO-203
 *    :fulfills: REQ_39, REQ_59
 * @endrst
 *
 * @brief Switches the light off when the timeout passed without user operation.
 *
 * Counts the cycles in which the power state is ON and the user does not operate the light.
 * A user operation, or a power state OFF, sets the count back to zero.
 */
void autoOff(void)
{
    static uint32_t inactiveTicks = 0u; /**< Cycles with the light ON since the last user operation. */

    if (isUserOperation() == TRUE)
    {
        inactiveTicks = 0u;
        RteSetAutoOffState(FALSE);
    }
    else if (RteGetPowerState() == POWER_STATE_OFF)
    {
        inactiveTicks = 0u;
    }
    else
    {
        inactiveTicks++;
        if (inactiveTicks >= calculateTimeoutTicks(CONFIG_AUTO_OFF_TIMEOUT, CONFIG_OS_TASK_PERIOD))
        {
            inactiveTicks = 0u;
            RteSetPowerState(POWER_STATE_OFF);
            RteSetAutoOffState(TRUE);
        }
    }
}
