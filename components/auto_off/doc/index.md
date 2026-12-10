# Software Detailed Design

```{toctree}
:maxdepth: 2
:caption: Table of Contents
```

## Introduction

Auto Off switches the light off by itself after a period without user operation, so that it does not burn all night.
It is a selectable feature of the product line.
A variant that has it lists `components/auto_off` in its `parts.cmake` and sets the KConfig option `AUTO_OFF`, which compiles the RTE interface and the call in SPLED.
`AUTO_OFF_TIMEOUT` sets the period.

## Design Considerations

```{spec} Automatic switch-off
:id: SWDD_AO-100
:refines: SWARCH_001, REQ_39

When the power state is ON and the user has not operated the light for the timeout, Auto Off sets the power state to OFF.
The timeout counts the task cycles after the cycle of the last user operation: the light switches off in the cycle that completes the timeout.
```

```{spec} Timer only while the light is on
:id: SWDD_AO-101
:refines: SWARCH_001

The timer runs only while the power state is ON.
While the power state is OFF, the timer stays at zero, so that the next switch-on starts a full timeout.
```

```{spec} User operation resets the timer
:id: SWDD_AO-102
:refines: SWARCH_001, REQ_40

A user operation sets the timer back to zero. A user operation is one of:

- a power key press, counted once per press through the power key event;
- a cycle in which the Up key is pressed;
- a cycle in which the Down key is pressed.

An Up or Down key held over many cycles is a continuous operation and keeps the timer at zero.
```

```{spec} Auto-off state
:id: SWDD_AO-103
:refines: SWARCH_001, REQ_59

The auto-off state is TRUE from the cycle in which Auto Off switched the light off, up to the next user operation.
From that operation on, it is FALSE. A switch-off by the user does not set it to TRUE.
```

```{spec} Timeout in task cycles
:id: SWDD_AO-104
:refines: SWARCH_001, REQ_39

The timeout is the KConfig value `AUTO_OFF_TIMEOUT` in seconds; the feature model limits it to 5 to 7200 seconds.
Auto Off converts it into task cycles of the period `OS_TASK_PERIOD`, rounded up, so that the light never switches off before the timeout.
The timer is a 32-bit counter, so it holds the longest timeout even at a task period of 1 ms.
```

## Interfaces

```{spec} Runnable
:id: SWDD_AO-200
:refines: SWARCH_001

Auto Off is called by its runnable `autoOff()` once per task cycle.
SPLED calls it after `powerSignalProcessing()` and before `lightController()`, so that a power key press is already applied to the power state and the light controller acts on a switch-off in the same cycle.
```

```{spec} User operation input
:id: SWDD_AO-201
:refines: SWARCH_001, REQ_40

Auto Off uses the RTE interface `RteGetPowerKeyPressedEvent()` for power key presses, and `RteIsKeyPressed()` with `CONTROL_KEY_UP` and `CONTROL_KEY_DOWN` for the Up and Down keys.
```

```{spec} Power state
:id: SWDD_AO-202
:refines: SWARCH_001, REQ_39

Auto Off uses the RTE interface `RteGetPowerState()` to read the power state, and `RteSetPowerState()` to set it to OFF when the timeout has passed.
```

```{spec} Auto-off state output
:id: SWDD_AO-203
:refines: SWARCH_001, REQ_59

Auto Off reports the auto-off state through the RTE interface `RteSetAutoOffState()`.
```

## Internal Behavior

```{mermaid}
graph TD
   Start[Start of cycle]
   Operation{User operation?}
   PowerOff{Power state OFF?}
   Reset[Timer = 0, auto-off state FALSE]
   Hold[Timer = 0]
   Count[Timer + 1]
   Timeout{Timer reached the timeout?}
   SwitchOff[Timer = 0, power state OFF, auto-off state TRUE]
   End[End of cycle]

   Start --> Operation
   Operation -->|Yes| Reset --> End
   Operation -->|No| PowerOff
   PowerOff -->|Yes| Hold --> End
   PowerOff -->|No| Count --> Timeout
   Timeout -->|Yes| SwitchOff --> End
   Timeout -->|No| End
```
