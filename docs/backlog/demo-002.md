# [DEMO-002] ✅ DONE - Auto Off

**Status**: Done (2026-12-10)
**Priority**: High
**Component**: `KConfig`, `components/`, `variants/`

**Summary**:
Als Nutzerin des Sleep Light möchte ich, dass das Licht nach einer Weile ohne Bedienung von
selbst ausgeht, damit es nicht die ganze Nacht brennt, wenn ich einschlafe.

**Description**:
Auto Off ist ein wählbares Feature der Produktlinie SPLed, kein fest eingebautes Verhalten
eines Produkts. Disco Light und Spa Light schalten sich nicht selbst aus und enthalten den Code
dafür nicht. Die Anforderungen stehen im Repository: REQ_39, REQ_40 und REQ_59.

**Acceptance Criteria**:
- [x] Eine neue Komponente setzt die drei Anforderungen um.
- [x] Das Feature ist über das Feature-Modell wählbar: ein Schalter und eine Zeitdauer.
- [x] Sleep Light und IDEA/Sloemada wählen es mit 10 Sekunden, Disco Light und Spa Light nicht.
- [x] Es gibt ein Detailed Design und Unit-Tests, die darauf verweisen.
- [x] Alle Varianten bauen, alle Tests sind grün, und der Bericht zeigt Coverage und Traceability.

**Scope Decisions**:
- **Namen** (Entscheidung des Autors, 2026-11-13): Die Komponente heißt `components/auto_off`,
  ihr Kürzel ist `AO` (`SWDD_AO-<n>`, `SWIMPL_AO-<n>`, `TS_AO-<n>`). Der KConfig-Schalter heißt
  `AUTO_OFF`, wie in REQ_39 und REQ_59 als Konfiguration vermerkt. Die Zeitdauer heißt
  `AUTO_OFF_TIMEOUT`, in Sekunden, Bereich 5 bis 7200 wie in REQ_39.
- **Timer nur bei eingeschaltetem Licht** (Entscheidung des Autors, 2026-11-13): Der Timer läuft
  nur, solange der Power-State `ON` ist. Ist das Licht aus, gibt es nichts abzuschalten.
- **Bedienung** (Entscheidung des Autors, 2026-11-13): Jeder Takt, in dem Up oder Down gedrückt
  ist, setzt den Timer zurück; eine gehaltene Taste zählt also als andauernde Bedienung. Die
  Power-Taste zählt über ihr Event, einmal pro Druck.
- **Auto-Off-Zustand** (Entscheidung des Autors, 2026-11-13): `RteSetAutoOffState()` meldet einen
  Bool: `TRUE`, sobald der Timer das Licht ausgeschaltet hat, `FALSE` ab der nächsten Bedienung.
  Dazu kommt `RteGetAutoOffState()`. Keine andere Komponente liest ihn; die Konsole zeigt ihn
  nicht an.
- **Mocks in den Unit-Tests** (Entscheidung des Autors, 2026-12-01): Die Unit-Tests von
  `auto_off` legen den Mock als `NiceMock<class_mockup>` an, nicht mit `CREATE_MOCK`. Ein Test
  ruft die Komponente über viele Takte auf, und jeder nicht erwartete RTE-Aufruf schreibt sonst
  eine gmock-Warnung ins Testprotokoll.
- **Titel der Tests** (Entscheidung des Autors, 2026-12-01): Der Titel eines `.. test::` ist der
  Name des Testfalls, wie GoogleTest ihn meldet: `<Suite>.<Test>` aus `TEST(<Suite>, <Test>)` oder
  `TEST_F(<Suite>, <Test>)`, z. B. `AutoOffTest.SwitchesOffAfterTimeout`. Die
  Traceability-Prüfung findet den Test nur unter diesem Namen.
