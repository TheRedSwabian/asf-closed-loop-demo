/**
 * @file test_auto_off.cc
 * @brief Unit tests of the auto_off component.
 */

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <vector>
using namespace testing;

extern "C"
{
#include "autoconf.h"
#include "auto_off.h"
#include "rte.h"
}

#include "mockup_components_auto_off.h"

/** Number of runnable calls without user activity after which the light goes off. */
static const uint32_t TIMEOUT_TICKS = (CONFIG_AUTO_OFF_TIMEOUT * 1000U) / CONFIG_OS_TASK_PERIOD;

/**
 * Simulates the RTE signals that auto_off reads and records what it writes.
 * Every test starts with the light OFF, no input active and the timer at zero.
 */
class AutoOffTest : public Test
{
protected:
    NiceMock<class_mockup> mock;

    PowerState powerState = POWER_STATE_OFF;
    bool_t powerKeyEvent = FALSE;
    bool_t upPressed = FALSE;
    bool_t downPressed = FALSE;

    std::vector<PowerState> powerStateWrites;
    std::vector<bool_t> autoOffStateWrites;

    void SetUp() override
    {
        ON_CALL(mock, RteGetPowerState()).WillByDefault(ReturnPointee(&powerState));
        ON_CALL(mock, RteGetPowerKeyPressedEvent()).WillByDefault(ReturnPointee(&powerKeyEvent));
        ON_CALL(mock, RteIsKeyPressed(CONTROL_KEY_UP)).WillByDefault(ReturnPointee(&upPressed));
        ON_CALL(mock, RteIsKeyPressed(CONTROL_KEY_DOWN)).WillByDefault(ReturnPointee(&downPressed));
        ON_CALL(mock, RteSetPowerState(_)).WillByDefault(Invoke([this](PowerState state)
                                                                {
            powerState = state;
            powerStateWrites.push_back(state); }));
        ON_CALL(mock, RteSetAutoOffState(_)).WillByDefault(Invoke([this](bool_t state)
                                                                  { autoOffStateWrites.push_back(state); }));

        // One call with the light OFF and no activity brings the timer of the component to zero.
        autoOff();
        powerStateWrites.clear();
        autoOffStateWrites.clear();
    }

    void TearDown() override
    {
        // auto_off only ever switches the light off, never on.
        for (const PowerState state : powerStateWrites)
        {
            EXPECT_EQ(state, POWER_STATE_OFF);
        }
    }

    void tick(uint32_t count)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            autoOff();
        }
    }

    /** Runs one call with a single input active, then releases it. */
    void tickWithActivity(bool_t *input)
    {
        *input = TRUE;
        autoOff();
        *input = FALSE;
    }

    /** Lets the timer run out once with the light ON. */
    void runIntoTimeout()
    {
        powerState = POWER_STATE_ON;
        tick(TIMEOUT_TICKS);
        ASSERT_EQ(powerState, POWER_STATE_OFF);
        powerStateWrites.clear();
        autoOffStateWrites.clear();
    }
};

/**
 * @rst
 * .. test:: AutoOffTest.SwitchesOffAfterTimeout
 *    :id: TS_AO-001
 *    :tests: SWDD_AO-100, SWDD_AO-103, SWDD_AO-200, SWDD_AO-202, SWDD_AO-203, SWDD_AO-300
 * @endrst
 */
TEST_F(AutoOffTest, SwitchesOffAfterTimeout)
{
    // Arrange
    powerState = POWER_STATE_ON;

    // Act: one call short of the timeout
    tick(TIMEOUT_TICKS - 1U);

    // Assert: the light is still on
    EXPECT_TRUE(powerStateWrites.empty());
    EXPECT_TRUE(autoOffStateWrites.empty());

    // Act: the call that reaches the timeout
    tick(1U);

    // Assert: the light is off and the auto-off state is reported
    EXPECT_EQ(powerStateWrites, std::vector<PowerState>({POWER_STATE_OFF}));
    EXPECT_EQ(autoOffStateWrites, std::vector<bool_t>({TRUE}));
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerDoesNotRunWhileOff
 *    :id: TS_AO-002
 *    :tests: SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerDoesNotRunWhileOff)
{
    // Act: far longer than the timeout with the light OFF
    tick(2U * TIMEOUT_TICKS);

    // Assert
    EXPECT_TRUE(powerStateWrites.empty());
    EXPECT_TRUE(autoOffStateWrites.empty());
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerStartsFromZeroWhenSwitchedOn
 *    :id: TS_AO-003
 *    :tests: SWDD_AO-100, SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerStartsFromZeroWhenSwitchedOn)
{
    // Arrange: the light was on for almost the timeout, then off for one call
    powerState = POWER_STATE_ON;
    tick(TIMEOUT_TICKS - 1U);
    powerState = POWER_STATE_OFF;
    tick(1U);
    powerState = POWER_STATE_ON;

    // Act
    tick(TIMEOUT_TICKS - 1U);

    // Assert: a full timeout has not passed since the light went on again
    EXPECT_TRUE(powerStateWrites.empty());

    // Act
    tick(1U);

    // Assert
    EXPECT_EQ(powerStateWrites, std::vector<PowerState>({POWER_STATE_OFF}));
}

/**
 * @rst
 * .. test:: AutoOffTest.UpKeyHeldResetsTimerEveryCall
 *    :id: TS_AO-004
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, UpKeyHeldResetsTimerEveryCall)
{
    // Arrange
    powerState = POWER_STATE_ON;
    tick(TIMEOUT_TICKS - 1U);

    // Act: Up held for longer than the timeout
    upPressed = TRUE;
    tick(2U * TIMEOUT_TICKS);
    upPressed = FALSE;
    tick(TIMEOUT_TICKS - 1U);

    // Assert: the light stays on until a full timeout after the key was released
    EXPECT_TRUE(powerStateWrites.empty());
    tick(1U);
    EXPECT_EQ(powerStateWrites, std::vector<PowerState>({POWER_STATE_OFF}));
}

/**
 * @rst
 * .. test:: AutoOffTest.DownKeyHeldResetsTimerEveryCall
 *    :id: TS_AO-005
 *    :tests: SWDD_AO-102, SWDD_AO-201
 * @endrst
 */
TEST_F(AutoOffTest, DownKeyHeldResetsTimerEveryCall)
{
    // Arrange
    powerState = POWER_STATE_ON;
    tick(TIMEOUT_TICKS - 1U);

    // Act: Down held for longer than the timeout
    downPressed = TRUE;
    tick(2U * TIMEOUT_TICKS);
    downPressed = FALSE;
    tick(TIMEOUT_TICKS - 1U);

    // Assert: the light stays on until a full timeout after the key was released
    EXPECT_TRUE(powerStateWrites.empty());
    tick(1U);
    EXPECT_EQ(powerStateWrites, std::vector<PowerState>({POWER_STATE_OFF}));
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
    // Arrange: the power key counts through its event only, never through its key state
    EXPECT_CALL(mock, RteIsKeyPressed(Ne(POWER_BUTTON_KEY))).Times(AnyNumber());
    EXPECT_CALL(mock, RteIsKeyPressed(POWER_BUTTON_KEY)).Times(0);
    powerState = POWER_STATE_ON;
    tick(TIMEOUT_TICKS - 1U);

    // Act: one power key event while the light stays on
    tickWithActivity(&powerKeyEvent);
    tick(TIMEOUT_TICKS - 1U);

    // Assert: the timer restarted with the event
    EXPECT_TRUE(powerStateWrites.empty());
    tick(1U);
    EXPECT_EQ(powerStateWrites, std::vector<PowerState>({POWER_STATE_OFF}));
}

/**
 * @rst
 * .. test:: AutoOffTest.AutoOffStateClearedByNextActivity
 *    :id: TS_AO-007
 *    :tests: SWDD_AO-102, SWDD_AO-103, SWDD_AO-201, SWDD_AO-203
 * @endrst
 */
TEST_F(AutoOffTest, AutoOffStateClearedByNextActivity)
{
    bool_t *const inputs[] = {&powerKeyEvent, &upPressed, &downPressed};

    for (bool_t *const input : inputs)
    {
        // Arrange
        runIntoTimeout();

        // Act: no activity while the light is off
        tick(2U * TIMEOUT_TICKS);

        // Assert: the auto-off state stays TRUE
        EXPECT_TRUE(autoOffStateWrites.empty());

        // Act: the next activity, with the light still off
        tickWithActivity(input);

        // Assert
        EXPECT_EQ(autoOffStateWrites, std::vector<bool_t>({FALSE}));
        EXPECT_TRUE(powerStateWrites.empty());
    }
}

/**
 * @rst
 * .. test:: AutoOffTest.ManualSwitchOffDoesNotSetAutoOffState
 *    :id: TS_AO-008
 *    :tests: SWDD_AO-103
 * @endrst
 */
TEST_F(AutoOffTest, ManualSwitchOffDoesNotSetAutoOffState)
{
    // Arrange: the light is on; power_signal_processing has just switched it off on a key press
    powerState = POWER_STATE_ON;
    tick(TIMEOUT_TICKS - 1U);
    powerState = POWER_STATE_OFF;

    // Act
    tickWithActivity(&powerKeyEvent);
    tick(2U * TIMEOUT_TICKS);

    // Assert
    EXPECT_TRUE(powerStateWrites.empty());
    for (const bool_t state : autoOffStateWrites)
    {
        EXPECT_EQ(state, FALSE);
    }
}

/**
 * @rst
 * .. test:: AutoOffTest.TimerRestartsAfterAutoOff
 *    :id: TS_AO-009
 *    :tests: SWDD_AO-100, SWDD_AO-101
 * @endrst
 */
TEST_F(AutoOffTest, TimerRestartsAfterAutoOff)
{
    // Arrange: the timer switched the light off, the user switches it on again
    runIntoTimeout();
    powerState = POWER_STATE_ON;

    // Act
    tick(TIMEOUT_TICKS - 1U);

    // Assert: a fresh timeout runs
    EXPECT_TRUE(powerStateWrites.empty());
    tick(1U);
    EXPECT_EQ(powerStateWrites, std::vector<PowerState>({POWER_STATE_OFF}));
    EXPECT_EQ(autoOffStateWrites, std::vector<bool_t>({TRUE}));
}
