---
status: Open
priority: High
component: "`build.sh` (`run_selftests`), `build.ps1` (its selftest step), `scripts/gate`, `.github/workflows/ci.yml`"
---

# [DEMO-013] The gate fails when a selftest fails

## Summary

As the presenter of the closed loop, I want `scripts/gate` to exit non-zero when a selftest fails, so that the loop never ends on a green gate while a test is red.

## Description

`scripts/gate` runs `./build.sh --install` and `./build.sh --selftests --marker gate_develop_pr`, and its exit code is the loop's verdict. `build.sh` runs pytest as `pytest ... || true`, in every branch of `run_selftests`, with the comment "Do not abort the script on test failures; the JUnit report is evaluated by CI". It then prints "Self tests completed." and "Script completed successfully." and exits 0. A red selftest therefore leaves the gate green.

The CI is not affected: its step "Deploy Test Results" runs `mikepenz/action-junit-report` with `if: always()` and `fail_on_failure: true`, so it fails on a red JUnit report. The local gate has no such step, and the loop does not read the report.

Seen on 2026-12-01 in avengineers/SPLed `develop`, which has the same `build.sh`: 1 selftest failed, and `./build.sh --selftests` ended with "Script completed successfully." and exit 0. The earlier demo runs ended on gate exit 0; whether a test was red in any of them is not known.

If `build.sh` returned pytest's exit code, the CI step would fail too. The report step would still run, because of `if: always()`. `build.ps1` is a peer of `build.sh` and gets the same behaviour.

## Acceptance criteria

- [ ] A test shows that `./build.sh --selftests` exits non-zero when pytest reports a failure, and 0 when every selected test passes; written before the change
- [ ] `scripts/gate` exits non-zero when a selftest fails
- [ ] `build.ps1 -selftests` exits non-zero on a failed test as well
- [ ] The CI still publishes the JUnit report of a failed run, and its job is red
- [ ] The gate passes on `develop`
