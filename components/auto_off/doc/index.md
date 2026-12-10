# Software Detailed Design

## Introduction

Auto Off switches the light off when nobody has operated it for a configurable time.
It is a selectable feature of the product line: only variants with `AUTO_OFF` contain the component.

## Design Considerations

```{spec} Timeout
:id: SWDD_AO-100
:refines: SWARCH_001, REQ_39

The timeout is `AUTO_OFF_TIMEOUT` seconds, configurable from 5 to 7200 seconds in the feature model.
The component counts it in task cycles: `AUTO_OFF_TIMEOUT * 1000 / OS_TASK_PERIOD`, with the task period in milliseconds.
```

```{spec} Timer Runs Only While the Light Is On
:id: SWDD_AO-101
:refines: SWARCH_001, REQ_39

The timer counts only the task cycles in which the power state is ON.
In a task cycle in which the power state is OFF, the timer is cleared, so switching the light on starts a full timeout.
```

```{spec} Switch Off at Timeout
:id: SWDD_AO-102
:refines: SWARCH_001, REQ_39

When the timer reaches the timeout, the component sets the power state to OFF with the RTE interface `RteSetPowerState()` and clears the timer.
```

```{spec} User Operation Resets the Timer
:id: SWDD_AO-103
:refines: SWARCH_001, REQ_40

A task cycle counts as user operation when the power key pressed event is set (`RteGetPowerKeyPressedEvent()`),
or when the Up or the Down control key is pressed (`RteIsKeyPressed()`).
Each such cycle clears the timer, so a held control key keeps the light on.
The power key counts once per press, through its event.
```

```{spec} Auto Off State Output
:id: SWDD_AO-104
:refines: SWARCH_001, REQ_59

The component reports the auto-off state with the RTE interface `RteSetAutoOffState()`:
`TRUE` in the task cycle in which the timer switches the light off, `FALSE` in each task cycle with user operation.
```

## Interfaces

```{spec} Runnable
:id: SWDD_AO-200
:refines: SWARCH_001

Auto Off is called by its runnable `autoOff()` in every task cycle, after the power signal processing and before the light controller.
The power state it reads therefore already includes a power key press of the same cycle,
and the light controller switches the light off in the same cycle as Auto Off.
```

## Function Flow

```{mermaid}
graph TD
   Start[Start]
   Operating{Power key event, Up or Down pressed?}
   Reset[Clear timer, set auto-off state FALSE]
   PowerOn{Power state ON?}
   Clear[Clear timer]
   Count[Increment timer]
   Timeout{Timer reached timeout?}
   SwitchOff[Clear timer, set power state OFF, set auto-off state TRUE]
   End[End]

   Start --> Operating
   Operating -->|Yes| Reset --> End
   Operating -->|No| PowerOn
   PowerOn -->|No| Clear --> End
   PowerOn -->|Yes| Count --> Timeout
   Timeout -->|No| End
   Timeout -->|Yes| SwitchOff --> End
```
