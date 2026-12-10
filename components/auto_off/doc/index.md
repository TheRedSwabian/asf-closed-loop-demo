# Software Detailed Design

```{toctree}
:maxdepth: 2
:caption: Table of Contents
```

## Introduction

The Auto Off component switches the light off after a period without user activity.
It is selected by the feature `AUTO_OFF`; the timeout is the feature parameter `AUTO_OFF_TIMEOUT`.

## Design Considerations

```{spec} Inactivity Timeout
:id: SWDD_AO-100
:refines: SWARCH_001, REQ_39

When the power state has been ON for `AUTO_OFF_TIMEOUT` seconds without user activity, the Auto Off component sets the power state to OFF.
The timeout is a configuration parameter between 5 and 7200 seconds.
It is converted at compile time into a number of runnable calls, using the OS task period `OS_TASK_PERIOD`.
The power state goes OFF on exactly the call that reaches this number.
The Auto Off component only ever sets the power state to OFF, never to ON.
```

```{spec} Timer Runs Only While On
:id: SWDD_AO-101
:refines: SWARCH_001, REQ_39

The timer counts only while the power state is ON.
While the power state is OFF, the timer stays at zero, so every switch-on starts a full timeout.
The timer is also set to zero when it has switched the light off.
```

```{spec} User Activity
:id: SWDD_AO-102
:refines: SWARCH_001, REQ_40

A runnable call counts as user activity when the power key pressed event is set, or the Up or Down control key is pressed.
A key that is held counts as activity in every call.
The power key counts through its event, once per press.
User activity sets the timer to zero.
```

```{spec} Auto-Off State
:id: SWDD_AO-103
:refines: SWARCH_001, REQ_59

The auto-off state is TRUE once the timer has switched the light off.
It is FALSE again from the next user activity on, whether the light is on or off.
Switching the light off with the power button never makes the auto-off state TRUE.
```

## Interfaces

```{spec} Runnable
:id: SWDD_AO-200
:refines: SWARCH_001

The Auto Off component is called by its runnable `autoOff()`.
```

```{spec} User Activity Input
:id: SWDD_AO-201
:refines: SWARCH_001, REQ_40

The Auto Off component uses the RTE interfaces `RteGetPowerKeyPressedEvent()` and `RteIsKeyPressed()` with the keys `CONTROL_KEY_UP` and `CONTROL_KEY_DOWN` to detect user activity.
```

```{spec} Power State Input and Output
:id: SWDD_AO-202
:refines: SWARCH_001, REQ_39

The Auto Off component uses the RTE interface `RteGetPowerState()` to read the power state, and `RteSetPowerState()` to switch the light off.
```

```{spec} Auto-Off State Output
:id: SWDD_AO-203
:refines: SWARCH_001, REQ_59

The Auto Off component uses the RTE interface `RteSetAutoOffState()` to communicate the auto-off state.
```

## Internal Behavior

```{spec} Decision per Call
:id: SWDD_AO-300
:refines: SWARCH_001, REQ_39, REQ_40

Each call of the runnable takes the following decision.
```

```{mermaid}
flowchart TD
    Start([autoOff])
    active{"User activity?"}
    on{"Power state ON?"}
    reached{"Timeout reached?"}
    Reset["Timer = 0<br/>Auto-off state = FALSE"]
    Hold["Timer = 0"]
    Count["Timer + 1"]
    Off["Timer = 0<br/>Power state = OFF<br/>Auto-off state = TRUE"]
    End([End])

    Start --> active
    active -- "yes" --> Reset --> End
    active -- "no" --> on
    on -- "no" --> Hold --> End
    on -- "yes" --> Count --> reached
    reached -- "yes" --> Off --> End
    reached -- "no" --> End
```
