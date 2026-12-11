# Software Detailed Design

```{toctree}
:maxdepth: 2
:caption: Table of Contents
```

## Introduction

Auto Off switches the light off by itself after a period without user activity, so that it does not stay on all night.
It is an optional feature of the product line: only variants with `AUTO_OFF` contain it.

## Design Considerations

```{spec} Switch off after the timeout
:id: SWDD_AO-100
:refines: SWARCH_001, REQ_39

When the power state is ON and no user activity has occurred for `AUTO_OFF_TIMEOUT` seconds, Auto Off sets the power state to OFF.
The light goes off in the cycle in which the timeout is reached, not one cycle earlier.
```

```{spec} Timer runs only while the light is on
:id: SWDD_AO-101
:refines: SWARCH_001, REQ_39

The timer advances only in cycles in which the power state is ON.
While the power state is OFF, the timer stays at zero, so a light switched off by the user is not switched off again later,
and a light switched on again starts with the full timeout.
```

```{spec} User activity resets the timer
:id: SWDD_AO-102
:refines: SWARCH_001, REQ_40

A cycle with user activity sets the timer to zero.
User activity is the power key event, which is set once per press, or the Up or Down key held down.
A held Up or Down key counts as activity in every cycle, so the light stays on while the user adjusts it.
```

```{spec} Configurable timeout
:id: SWDD_AO-103
:refines: SWARCH_001, REQ_39

The timeout is set by `AUTO_OFF_TIMEOUT` in seconds, between 5 and 7200.
Auto Off converts it into task cycles as `AUTO_OFF_TIMEOUT * 1000 / OS_TASK_PERIOD`.
`OS_TASK_PERIOD` must be greater than 0 and divide `AUTO_OFF_TIMEOUT * 1000` evenly; otherwise the build fails, because the light would switch off early.
```

```{spec} Auto-off state
:id: SWDD_AO-104
:refines: SWARCH_001, REQ_59

The auto-off state is TRUE from the cycle in which Auto Off switched the light off, and FALSE from the next cycle with user activity.
```

## Interfaces

```{spec} Runnable
:id: SWDD_AO-200
:refines: SWARCH_001

Auto Off is called by its runnable `autoOff()` once per task cycle, after `powerSignalProcessing()` and before `lightController()`,
so the light goes off in the same cycle.
```

```{spec} User activity inputs
:id: SWDD_AO-201
:refines: SWARCH_001, REQ_40

Auto Off reads the power key event with the RTE interface `RteGetPowerKeyPressedEvent()`,
and the Up and Down keys with `RteIsKeyPressed(CONTROL_KEY_UP)` and `RteIsKeyPressed(CONTROL_KEY_DOWN)`.
```

```{spec} Power state input and output
:id: SWDD_AO-202
:refines: SWARCH_001, REQ_39

Auto Off reads the power state with the RTE interface `RteGetPowerState()` and switches the light off with `RteSetPowerState(POWER_STATE_OFF)`.
```

```{spec} Auto-off state output
:id: SWDD_AO-203
:refines: SWARCH_001, REQ_59

Auto Off writes the auto-off state in every cycle with the RTE interface `RteSetAutoOffState()`.
`RteGetAutoOffState()` returns it.
```

## Internal Behavior

```{mermaid}
stateDiagram-v2
    [*] --> Idle: timer = 0
    Idle --> Idle : user activity / auto-off state FALSE
    Idle --> Counting : power state ON
    Counting --> Idle : power state OFF
    Counting --> Counting : user activity / timer = 0, auto-off state FALSE
    Counting --> Counting : no activity / timer + 1
    Counting --> Idle : timer reaches timeout / power state OFF, auto-off state TRUE
```
