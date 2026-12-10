/**
 * @file
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
using namespace testing;

extern "C"
{
#include "auto_off.h"
#include "rte.h"
#include "autoconf.h"
    extern uint32_t calculateTimeoutTicks(uint32_t timeoutSeconds, uint32_t taskPeriodMs);
}

#include "mockup_components_auto_off.h"

static_assert((CONFIG_AUTO_OFF_TIMEOUT * 1000) % CONFIG_OS_TASK_PERIOD == 0,
              "The tests expect a timeout that is a whole number of task cycles");

/** Number of task cycles without user operation after which the light switches off. */
static const uint32_t TIMEOUT_TICKS = (uint32_t)(CONFIG_AUTO_OFF_TIMEOUT * 1000 / CONFIG_OS_TASK_PERIOD);

/**
 * The RTE is a NiceMock, so a test states only the calls it checks.
 * The power state behaves like the RTE signal: RteSetPowerState() changes what RteGetPowerState() returns.
 */
class AutoOffTest : public Test
{
protected:
    NiceMock<class_mockup> mock;
    PowerState powerState = POWER_STATE_OFF;

    void SetUp() override
    {
        ON_CALL(mock, RteGetPowerState()).WillByDefault(ReturnPointee(&powerState));
        ON_CALL(mock, RteSetPowerState(_)).WillByDefault(SaveArg<0>(&powerState));
        allowOutputs();
        // One cycle with the light OFF and no operation clears the timer left by an earlier test.
        autoOff();
    }

    /**
     * A NiceMock still fails a call that matches none of the expectations set for its method.
     * These catch-all expectations are the oldest, so every expectation a test sets later wins.
     */
    void allowOutputs()
    {
        EXPECT_CALL(mock, RteSetPowerState(_)).Times(AnyNumber());
        EXPECT_CALL(mock, RteSetAutoOffState(_)).Times(AnyNumber());
    }

    /** Checks the expectations set so far and starts a new set. */
    void checkpoint()
    {
        Mock::VerifyAndClearExpectations(&mock);
        allowOutputs();
    }

    static void runCycles(uint32_t cycles)
    {
        for (uint32_t i = 0; i < cycles; i++)
        {
            autoOff();
        }
    }

    void holdKey(int32_t keyCode, bool_t pressed)
    {
        ON_CALL(mock, RteIsKeyPressed(keyCode)).WillByDefault(Return(pressed));
    }

    /** One cycle in which the power key was pressed and the power state was toggled before Auto Off runs. */
    void pressPowerKey()
    {
        powerState = (powerState == POWER_STATE_OFF) ? POWER_STATE_ON : POWER_STATE_OFF;
        EXPECT_CALL(mock, RteGetPowerKeyPressedEvent()).WillOnce(Return(TRUE)).WillRepeatedly(Return(FALSE));
        autoOff();
    }

    /** Lets the timer run out with the light ON, so that Auto Off switches it off. */
    void runUntilAutoOff()
    {
        powerState = POWER_STATE_ON;
        EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(1);
        runCycles(TIMEOUT_TICKS);
        ASSERT_EQ(powerState, POWER_STATE_OFF);
        checkpoint();
    }
};

/**
 * @rst
 * .. test:: AutoOffTest.SwitchesOffAfterTimeout
 *    :id: TS_AO-001
 *    :tests: SWDD_AO-100, SWDD_AO-200, SWDD_AO-202, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, SwitchesOffAfterTimeout)
{
    powerState = POWER_STATE_ON;
    EXPECT_CALL(mock, RteSetPowerState(POWER_STATE_OFF)).Times(1);
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(1);

    runCycles(TIMEOUT_TICKS);

    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.StaysOnOneTickBeforeTimeout
 *    :id: TS_AO-002
 *    :tests: SWDD_AO-100
 * @endrst
 */
TEST_F(AutoOffTest, StaysOnOneTickBeforeTimeout)
{
    powerState = POWER_STATE_ON;
    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);

    runCycles(TIMEOUT_TICKS - 1u);

    EXPECT_EQ(powerState, POWER_STATE_ON);
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerDoesNotRunWhileLightIsOff
 *    :id: TS_AO-003
 *    :tests: SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerDoesNotRunWhileLightIsOff)
{
    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);

    // Light OFF for longer than the timeout: nothing is switched.
    runCycles(2u * TIMEOUT_TICKS);

    // Had the timer run while the light was OFF, the light would now switch off before the timeout.
    powerState = POWER_STATE_ON;
    runCycles(TIMEOUT_TICKS - 1u);

    EXPECT_EQ(powerState, POWER_STATE_ON);
}

/**
 * @rst
 * .. test:: AutoOffTest.ManualSwitchOffPreventsAutoOff
 *    :id: TS_AO-004
 *    :tests: SWDD_AO-101, SWDD_AO-102, SWDD_AO-103, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, ManualSwitchOffPreventsAutoOff)
{
    powerState = POWER_STATE_ON;
    runCycles(TIMEOUT_TICKS / 2u);

    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);
    EXPECT_CALL(mock, RteSetAutoOffState(FALSE)).Times(1);

    pressPowerKey();
    ASSERT_EQ(powerState, POWER_STATE_OFF);
    runCycles(2u * TIMEOUT_TICKS);
}

/**
 * @rst
 * .. test:: AutoOffTest.PowerPressSwitchingOnStartsFreshTimeout
 *    :id: TS_AO-005
 *    :tests: SWDD_AO-100, SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, PowerPressSwitchingOnStartsFreshTimeout)
{
    runUntilAutoOff();

    pressPowerKey();
    ASSERT_EQ(powerState, POWER_STATE_ON);

    // The cycle of the press does not count: the full timeout follows it.
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);
    runCycles(TIMEOUT_TICKS - 1u);
    ASSERT_EQ(powerState, POWER_STATE_ON);
    checkpoint();

    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(1);
    autoOff();
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.HeldUpKeyKeepsResettingTimer
 *    :id: TS_AO-006
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, HeldUpKeyKeepsResettingTimer)
{
    powerState = POWER_STATE_ON;
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);

    holdKey(CONTROL_KEY_UP, TRUE);
    runCycles(3u * TIMEOUT_TICKS);
    ASSERT_EQ(powerState, POWER_STATE_ON);

    // The timeout starts after the last cycle with the key held.
    holdKey(CONTROL_KEY_UP, FALSE);
    runCycles(TIMEOUT_TICKS - 1u);
    ASSERT_EQ(powerState, POWER_STATE_ON);
    checkpoint();

    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(1);
    autoOff();
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.HeldDownKeyKeepsResettingTimer
 *    :id: TS_AO-007
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, HeldDownKeyKeepsResettingTimer)
{
    powerState = POWER_STATE_ON;
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);

    holdKey(CONTROL_KEY_DOWN, TRUE);
    runCycles(3u * TIMEOUT_TICKS);
    ASSERT_EQ(powerState, POWER_STATE_ON);

    holdKey(CONTROL_KEY_DOWN, FALSE);
    runCycles(TIMEOUT_TICKS - 1u);
    ASSERT_EQ(powerState, POWER_STATE_ON);
    checkpoint();

    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(1);
    autoOff();
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.PowerPressAfterAutoOffClearsState
 *    :id: TS_AO-008
 *    :tests: SWDD_AO-103, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, PowerPressAfterAutoOffClearsState)
{
    runUntilAutoOff();

    // Without operation the state stays TRUE.
    EXPECT_CALL(mock, RteSetAutoOffState(_)).Times(0);
    runCycles(TIMEOUT_TICKS);
    checkpoint();

    EXPECT_CALL(mock, RteSetAutoOffState(FALSE)).Times(1);
    pressPowerKey();
}

/**
 * @rst
 * .. test:: AutoOffTest.UpKeyAfterAutoOffClearsState
 *    :id: TS_AO-009
 *    :tests: SWDD_AO-103, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, UpKeyAfterAutoOffClearsState)
{
    runUntilAutoOff();

    EXPECT_CALL(mock, RteSetAutoOffState(_)).Times(0);
    runCycles(TIMEOUT_TICKS);
    checkpoint();

    EXPECT_CALL(mock, RteSetAutoOffState(FALSE)).Times(1);
    holdKey(CONTROL_KEY_UP, TRUE);
    autoOff();
}

/**
 * @rst
 * .. test:: AutoOffTest.DownKeyAfterAutoOffClearsState
 *    :id: TS_AO-010
 *    :tests: SWDD_AO-103, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, DownKeyAfterAutoOffClearsState)
{
    runUntilAutoOff();

    EXPECT_CALL(mock, RteSetAutoOffState(_)).Times(0);
    runCycles(TIMEOUT_TICKS);
    checkpoint();

    EXPECT_CALL(mock, RteSetAutoOffState(FALSE)).Times(1);
    holdKey(CONTROL_KEY_DOWN, TRUE);
    autoOff();
}

/**
 * @rst
 * .. test:: AutoOffTest.TimeoutTicksFollowTaskPeriod
 *    :id: TS_AO-011
 *    :tests: SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, TimeoutTicksFollowTaskPeriod)
{
    // The longest timeout fits the 32-bit counter at a 1 ms task period.
    EXPECT_EQ(calculateTimeoutTicks(7200u, 1u), 7200000u);
    EXPECT_EQ(calculateTimeoutTicks(7200u, 10u), 720000u);
    EXPECT_EQ(calculateTimeoutTicks(5u, 10u), 500u);
    // A fraction of a cycle rounds up, so the light never switches off before the timeout.
    EXPECT_EQ(calculateTimeoutTicks(5u, 16u), 313u);
    EXPECT_EQ(calculateTimeoutTicks(CONFIG_AUTO_OFF_TIMEOUT, CONFIG_OS_TASK_PERIOD), TIMEOUT_TICKS);
}
