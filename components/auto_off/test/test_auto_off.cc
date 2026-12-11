/**
 * @file test_auto_off.cc
 * @brief Unit tests for the auto_off component.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
using namespace testing;

extern "C"
{
#include "autoconf.h"
#include "auto_off.h"
#include "rte.h"
}

#include "mockup_components_auto_off.h"

/** Number of task cycles without user activity after which the light switches off. */
static const uint32_t TIMEOUT_TICKS = ((uint32_t)CONFIG_AUTO_OFF_TIMEOUT * 1000u) / (uint32_t)CONFIG_OS_TASK_PERIOD;

/**
 * The fixture keeps the RTE signals in member variables, so a test runs the
 * component over many cycles like the scheduler does. NiceMock keeps the many
 * calls each cycle makes out of the test log.
 */
class AutoOffTest : public Test
{
protected:
    NiceMock<class_mockup> mock;

    PowerState powerState = POWER_STATE_OFF;
    bool_t powerKeyEvent = FALSE;
    bool_t powerKeyHeld = FALSE;
    bool_t upKeyHeld = FALSE;
    bool_t downKeyHeld = FALSE;
    bool_t autoOffState = FALSE;

    void SetUp() override
    {
        ON_CALL(mock, RteGetPowerState()).WillByDefault(ReturnPointee(&powerState));
        ON_CALL(mock, RteSetPowerState(_)).WillByDefault(SaveArg<0>(&powerState));
        ON_CALL(mock, RteGetPowerKeyPressedEvent()).WillByDefault(ReturnPointee(&powerKeyEvent));
        ON_CALL(mock, RteIsKeyPressed(_)).WillByDefault(Return(FALSE));
        ON_CALL(mock, RteIsKeyPressed(POWER_BUTTON_KEY)).WillByDefault(ReturnPointee(&powerKeyHeld));
        ON_CALL(mock, RteIsKeyPressed(CONTROL_KEY_UP)).WillByDefault(ReturnPointee(&upKeyHeld));
        ON_CALL(mock, RteIsKeyPressed(CONTROL_KEY_DOWN)).WillByDefault(ReturnPointee(&downKeyHeld));
        ON_CALL(mock, RteSetAutoOffState(_)).WillByDefault(SaveArg<0>(&autoOffState));

        // The component keeps its timer between tests. One cycle with the light
        // off and a key held brings it back to its initial state.
        upKeyHeld = TRUE;
        autoOff();
        upKeyHeld = FALSE;
    }

    /** One cycle in which the power key event arrives and power signal processing toggles the power state. */
    void pressPowerKey()
    {
        powerKeyEvent = TRUE;
        powerState = (powerState == POWER_STATE_OFF) ? POWER_STATE_ON : POWER_STATE_OFF;
        autoOff();
        powerKeyEvent = FALSE;
    }

    void runCycles(uint32_t cycles)
    {
        for (uint32_t cycle = 0; cycle < cycles; cycle++)
        {
            autoOff();
        }
    }
};

/**
 * @rst
 * .. test:: AutoOffTest.StaysOnOneCycleBeforeTimeout
 *    :id: TS_AO-001
 *    :tests: SWDD_AO-100, SWDD_AO-103, SWDD_AO-200, SWDD_AO-202
 * @endrst
 */
TEST_F(AutoOffTest, StaysOnOneCycleBeforeTimeout)
{
    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);

    pressPowerKey();
    runCycles(TIMEOUT_TICKS - 1u);

    EXPECT_EQ(powerState, POWER_STATE_ON);
    EXPECT_EQ(autoOffState, FALSE);
}

/**
 * @rst
 * .. test:: AutoOffTest.SwitchesOffAtTimeout
 *    :id: TS_AO-002
 *    :tests: SWDD_AO-100, SWDD_AO-103, SWDD_AO-104, SWDD_AO-200, SWDD_AO-202, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, SwitchesOffAtTimeout)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS - 1u);

    EXPECT_CALL(mock, RteSetPowerState(POWER_STATE_OFF)).Times(1);
    runCycles(1u);

    EXPECT_EQ(powerState, POWER_STATE_OFF);
    EXPECT_EQ(autoOffState, TRUE);
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerDoesNotRunWhileLightIsOff
 *    :id: TS_AO-003
 *    :tests: SWDD_AO-101, SWDD_AO-202
 * @endrst
 */
TEST_F(AutoOffTest, TimerDoesNotRunWhileLightIsOff)
{
    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);

    runCycles(2u * TIMEOUT_TICKS);

    EXPECT_EQ(powerState, POWER_STATE_OFF);
    EXPECT_EQ(autoOffState, FALSE);
}

/**
 * @rst
 * .. test:: AutoOffTest.UpKeyHeldResetsTimerEveryCycle
 *    :id: TS_AO-004
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, UpKeyHeldResetsTimerEveryCycle)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS - 1u);

    upKeyHeld = TRUE;
    runCycles(2u * TIMEOUT_TICKS);
    upKeyHeld = FALSE;
    runCycles(TIMEOUT_TICKS - 1u);
    EXPECT_EQ(powerState, POWER_STATE_ON);

    runCycles(1u);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.DownKeyHeldResetsTimerEveryCycle
 *    :id: TS_AO-005
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, DownKeyHeldResetsTimerEveryCycle)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS - 1u);

    downKeyHeld = TRUE;
    runCycles(2u * TIMEOUT_TICKS);
    downKeyHeld = FALSE;
    runCycles(TIMEOUT_TICKS - 1u);
    EXPECT_EQ(powerState, POWER_STATE_ON);

    runCycles(1u);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.PowerKeyEventResetsTimer
 *    :id: TS_AO-006
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, PowerKeyEventResetsTimer)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS - 1u);

    // The event alone, with the power state left ON, so that the reset cannot
    // come from the light being switched off.
    powerKeyEvent = TRUE;
    runCycles(1u);
    powerKeyEvent = FALSE;
    runCycles(TIMEOUT_TICKS - 1u);
    EXPECT_EQ(powerState, POWER_STATE_ON);

    runCycles(1u);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.HeldPowerKeyCountsOncePerPress
 *    :id: TS_AO-007
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, HeldPowerKeyCountsOncePerPress)
{
    EXPECT_CALL(mock, RteIsKeyPressed(_)).Times(AnyNumber());
    EXPECT_CALL(mock, RteIsKeyPressed(POWER_BUTTON_KEY)).Times(0);

    pressPowerKey();
    powerKeyHeld = TRUE;
    runCycles(TIMEOUT_TICKS - 1u);
    EXPECT_EQ(powerState, POWER_STATE_ON);

    runCycles(1u);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.UserSwitchOffStopsTimer
 *    :id: TS_AO-008
 *    :tests: SWDD_AO-101, SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, UserSwitchOffStopsTimer)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS / 2u);
    pressPowerKey();

    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);
    runCycles(2u * TIMEOUT_TICKS);

    EXPECT_EQ(powerState, POWER_STATE_OFF);
    EXPECT_EQ(autoOffState, FALSE);
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerStaysAtZeroWhileLightIsOff
 *    :id: TS_AO-011
 *    :tests: SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerStaysAtZeroWhileLightIsOff)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS - 1u);

    // The power state changes without a key event, so only the OFF state can
    // set the timer back.
    powerState = POWER_STATE_OFF;
    runCycles(1u);
    powerState = POWER_STATE_ON;
    runCycles(TIMEOUT_TICKS - 1u);
    EXPECT_EQ(powerState, POWER_STATE_ON);

    runCycles(1u);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}

/**
 * @rst
 * .. test:: AutoOffTest.SwitchOnAfterAutoOffRestartsTimer
 *    :id: TS_AO-009
 *    :tests: SWDD_AO-101, SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, SwitchOnAfterAutoOffRestartsTimer)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS);
    ASSERT_EQ(powerState, POWER_STATE_OFF);
    ASSERT_EQ(autoOffState, TRUE);

    pressPowerKey();
    EXPECT_EQ(autoOffState, FALSE);
    runCycles(TIMEOUT_TICKS - 1u);
    EXPECT_EQ(powerState, POWER_STATE_ON);

    runCycles(1u);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
    EXPECT_EQ(autoOffState, TRUE);
}

/**
 * @rst
 * .. test:: AutoOffTest.AutoOffStateStaysTrueUntilNextActivity
 *    :id: TS_AO-010
 *    :tests: SWDD_AO-104, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, AutoOffStateStaysTrueUntilNextActivity)
{
    pressPowerKey();
    runCycles(TIMEOUT_TICKS);
    ASSERT_EQ(autoOffState, TRUE);

    runCycles(2u * TIMEOUT_TICKS);
    EXPECT_EQ(autoOffState, TRUE);

    // An Up or Down key counts as activity even while the light is off.
    downKeyHeld = TRUE;
    runCycles(1u);
    EXPECT_EQ(autoOffState, FALSE);
    EXPECT_EQ(powerState, POWER_STATE_OFF);
}
