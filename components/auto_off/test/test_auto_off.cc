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

/** Number of task cycles without user operation after which the light switches off. */
static constexpr uint32_t kTimeoutTicks = (uint32_t)((CONFIG_AUTO_OFF_TIMEOUT * 1000u) / CONFIG_OS_TASK_PERIOD);
static_assert(kTimeoutTicks >= 2u, "The tests count to one cycle before the timeout, so they need at least two cycles.");

/**
 * The fixture keeps the RTE signals in member variables, so that a test can run the
 * component over many task cycles. pressPower() plays the part of power signal processing,
 * which runs before autoOff() in every task cycle: it toggles the power state and raises
 * the power key pressed event for one cycle.
 */
class AutoOffTest : public Test
{
protected:
    NiceMock<class_mockup> mock;
    PowerState powerState = POWER_STATE_OFF;
    bool_t powerKeyPressedEvent = FALSE;
    bool_t upPressed = FALSE;
    bool_t downPressed = FALSE;
    bool_t autoOffState = FALSE;

    void SetUp() override
    {
        ON_CALL(mock, RteGetPowerState()).WillByDefault(Invoke([this]()
                                                               { return powerState; }));
        ON_CALL(mock, RteSetPowerState(_)).WillByDefault(Invoke([this](PowerState state)
                                                                { powerState = state; }));
        ON_CALL(mock, RteGetPowerKeyPressedEvent()).WillByDefault(Invoke([this]()
                                                                          { return powerKeyPressedEvent; }));
        ON_CALL(mock, RteIsKeyPressed(_)).WillByDefault(Return(FALSE));
        ON_CALL(mock, RteIsKeyPressed(CONTROL_KEY_UP)).WillByDefault(Invoke([this](int32_t)
                                                                            { return upPressed; }));
        ON_CALL(mock, RteIsKeyPressed(CONTROL_KEY_DOWN)).WillByDefault(Invoke([this](int32_t)
                                                                              { return downPressed; }));
        ON_CALL(mock, RteSetAutoOffState(_)).WillByDefault(Invoke([this](bool_t state)
                                                                  { autoOffState = state; }));

        // One cycle with the light off clears the timer the previous test left behind.
        autoOff();
    }

    void runCycles(uint32_t cycles)
    {
        for (uint32_t cycle = 0u; cycle < cycles; cycle++)
        {
            autoOff();
        }
    }

    void pressPower()
    {
        powerState = (powerState == POWER_STATE_OFF) ? POWER_STATE_ON : POWER_STATE_OFF;
        powerKeyPressedEvent = TRUE;
        autoOff();
        powerKeyPressedEvent = FALSE;
    }

    void switchOffByTimer()
    {
        pressPower();
        runCycles(kTimeoutTicks);
        ASSERT_EQ(POWER_STATE_OFF, powerState);
        ASSERT_EQ(TRUE, autoOffState);
    }
};

/**
 * @rst
 * .. test:: AutoOffTest.TimerDoesNotRunWhileLightIsOff
 *    :id: TS_AO-001
 *    :tests: SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerDoesNotRunWhileLightIsOff)
{
    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);

    runCycles(2u * kTimeoutTicks);

    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(FALSE, autoOffState);
}

/**
 * @rst
 * .. test:: AutoOffTest.SwitchesOffExactlyAtTimeout
 *    :id: TS_AO-002
 *    :tests: SWDD_AO-100, SWDD_AO-102, SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, SwitchesOffExactlyAtTimeout)
{
    pressPower();

    {
        InSequence seq;
        EXPECT_CALL(mock, RteSetPowerState(POWER_STATE_OFF)).Times(1);
        EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(1);
    }

    runCycles(kTimeoutTicks - 1u);
    EXPECT_EQ(POWER_STATE_ON, powerState);
    EXPECT_EQ(FALSE, autoOffState);

    runCycles(1u);
    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(TRUE, autoOffState);
}

/**
 * @rst
 * .. test:: AutoOffTest.ManualSwitchOffPreventsAutoOff
 *    :id: TS_AO-003
 *    :tests: SWDD_AO-101, SWDD_AO-103
 * @endrst
 */
TEST_F(AutoOffTest, ManualSwitchOffPreventsAutoOff)
{
    pressPower();
    runCycles(kTimeoutTicks - 1u);

    EXPECT_CALL(mock, RteSetPowerState(_)).Times(0);
    EXPECT_CALL(mock, RteSetAutoOffState(_)).Times(AnyNumber());
    EXPECT_CALL(mock, RteSetAutoOffState(TRUE)).Times(0);

    pressPower();
    runCycles(2u * kTimeoutTicks);

    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(FALSE, autoOffState);
}

/**
 * @rst
 * .. test:: AutoOffTest.SwitchingOnAgainStartsFreshTimeout
 *    :id: TS_AO-004
 *    :tests: SWDD_AO-100, SWDD_AO-103
 * @endrst
 */
TEST_F(AutoOffTest, SwitchingOnAgainStartsFreshTimeout)
{
    pressPower();
    runCycles(kTimeoutTicks - 1u);
    pressPower();
    runCycles(3u);
    pressPower();

    runCycles(kTimeoutTicks - 1u);
    EXPECT_EQ(POWER_STATE_ON, powerState);

    runCycles(1u);
    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(TRUE, autoOffState);
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerRestartsAfterLightWasOff
 *    :id: TS_AO-005
 *    :tests: SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerRestartsAfterLightWasOff)
{
    // The power state changes without a power key event, so only the light-off cycle can clear the timer.
    powerState = POWER_STATE_ON;
    runCycles(kTimeoutTicks - 1u);
    powerState = POWER_STATE_OFF;
    runCycles(1u);
    powerState = POWER_STATE_ON;

    runCycles(kTimeoutTicks - 1u);
    EXPECT_EQ(POWER_STATE_ON, powerState);

    runCycles(1u);
    EXPECT_EQ(POWER_STATE_OFF, powerState);
}

/**
 * @rst
 * .. test:: AutoOffTest.HeldUpKeyKeepsLightOn
 *    :id: TS_AO-006
 *    :tests: SWDD_AO-103
 * @endrst
 */
TEST_F(AutoOffTest, HeldUpKeyKeepsLightOn)
{
    pressPower();
    runCycles(kTimeoutTicks - 1u);

    upPressed = TRUE;
    runCycles(3u * kTimeoutTicks);
    EXPECT_EQ(POWER_STATE_ON, powerState);

    upPressed = FALSE;
    runCycles(kTimeoutTicks - 1u);
    EXPECT_EQ(POWER_STATE_ON, powerState);

    runCycles(1u);
    EXPECT_EQ(POWER_STATE_OFF, powerState);
}

/**
 * @rst
 * .. test:: AutoOffTest.HeldDownKeyKeepsLightOn
 *    :id: TS_AO-007
 *    :tests: SWDD_AO-103
 * @endrst
 */
TEST_F(AutoOffTest, HeldDownKeyKeepsLightOn)
{
    pressPower();
    runCycles(kTimeoutTicks - 1u);

    downPressed = TRUE;
    runCycles(3u * kTimeoutTicks);
    EXPECT_EQ(POWER_STATE_ON, powerState);

    downPressed = FALSE;
    runCycles(kTimeoutTicks - 1u);
    EXPECT_EQ(POWER_STATE_ON, powerState);

    runCycles(1u);
    EXPECT_EQ(POWER_STATE_OFF, powerState);
}

/**
 * @rst
 * .. test:: AutoOffTest.PowerPressClearsAutoOffState
 *    :id: TS_AO-008
 *    :tests: SWDD_AO-103, SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, PowerPressClearsAutoOffState)
{
    switchOffByTimer();

    pressPower();
    EXPECT_EQ(POWER_STATE_ON, powerState);
    EXPECT_EQ(FALSE, autoOffState);

    // The power press also started a fresh timeout.
    runCycles(kTimeoutTicks - 1u);
    EXPECT_EQ(POWER_STATE_ON, powerState);
    runCycles(1u);
    EXPECT_EQ(POWER_STATE_OFF, powerState);
}

/**
 * @rst
 * .. test:: AutoOffTest.UpPressClearsAutoOffStateWhileLightStaysOff
 *    :id: TS_AO-009
 *    :tests: SWDD_AO-103, SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, UpPressClearsAutoOffStateWhileLightStaysOff)
{
    switchOffByTimer();

    upPressed = TRUE;
    runCycles(1u);

    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(FALSE, autoOffState);
}

/**
 * @rst
 * .. test:: AutoOffTest.DownPressClearsAutoOffStateWhileLightStaysOff
 *    :id: TS_AO-010
 *    :tests: SWDD_AO-103, SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, DownPressClearsAutoOffStateWhileLightStaysOff)
{
    switchOffByTimer();

    downPressed = TRUE;
    runCycles(1u);

    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(FALSE, autoOffState);
}

/**
 * @rst
 * .. test:: AutoOffTest.AutoOffStateStaysTrueWithoutOperation
 *    :id: TS_AO-011
 *    :tests: SWDD_AO-104
 * @endrst
 */
TEST_F(AutoOffTest, AutoOffStateStaysTrueWithoutOperation)
{
    switchOffByTimer();

    EXPECT_CALL(mock, RteSetAutoOffState(_)).Times(0);
    runCycles(2u * kTimeoutTicks);

    EXPECT_EQ(POWER_STATE_OFF, powerState);
    EXPECT_EQ(TRUE, autoOffState);
}
