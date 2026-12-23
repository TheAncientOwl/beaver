---
name: beaver-imgui-test-engine
description: Beaver ImGui Test Engine integration, UI automation, Dummy plugin fixtures, and GUI regression workflow.
---

# Beaver ImGui Test Engine

Load with `beaver-cpp-development` and `beaver-app-ui` for Beaver UI automation
or test-engine lifecycle work. Load `beaver-logs-plugin` when a scenario selects,
loads, filters, searches, or navigates logs through a plugin.

## Integration boundaries

- Keep Test Engine support behind `BEAVER_ENABLE_IMGUI_TEST_ENGINE`.
- Build Dear ImGui core and the test engine with identical ImGui definitions,
  including `IMGUI_ENABLE_TEST_ENGINE`.
- Pin the engine to the Dear ImGui revision compatible with the
  `external/imgui` submodule.
- Keep test registration under `src/Beaver/test/`; production views must not
  depend on test implementation code.
- Expose the test registration callback through the render configuration and
  avoid adding test-engine types to public application APIs.
- In regular builds, retain a disabled/excluded test object target so
  `compile_commands.json` still gives editor tooling a valid command for test
  sources.

## Renderer lifecycle

- Create the ImGui context before starting the test engine.
- Start the engine after ImGui backends are initialized and register tests
  before the render loop.
- Render Test Engine windows inside the active ImGui frame, before
  `ImGui::Render()`.
- When interactive Test Engine windows are enabled, render them only while no
  test is running. They can cover application controls and intercept
  coordinate-based input; show them again after the run completes.
- Call `PostSwap()` after each presented frame.
- Stop the engine before ImGui backend shutdown.
- Destroy the ImGui context before destroying the test-engine context.
- Propagate queue completion and test failure to the executable exit code.

## CTest fixture

- Use `build-ui/ui-test-home` and recreate it for every run.
- Stage the Dummy logs plugin in
  `${HOME}/.beaver/plugins/logs/`.
- Start without plugin configuration so the scenario proves the Settings
  dropdown can discover and select Dummy.
- Build the Dummy plugin as a dependency of the UI-enabled Beaver target.
- Keep the CTest wrapper script responsible for cleaning, staging, launching,
  and propagating the UI process result.
- Keep CTest's `TIMEOUT` and the command-line Test Engine's
  `ConfigWatchdogKillApp` budget aligned; increasing only CTest's timeout does
  not prevent the Test Engine from exiting the app first. Both are 300 seconds
  in the current fixture. Preserve the independent per-test watchdog unless
  logs show a legitimate individual scenario exceeds it.
- When CI fails, inspect `[Watchdog]` output to identify whether the per-test
  watchdog, app watchdog, or CTest timeout fired before changing a budget.
  Assertions completing before a teardown failure do not by themselves mean
  CTest's timeout was responsible.

## Automation design

- Register focused named scenarios by user workflow, not by generic widget type.
- Prefer observable UI/application behavior over ImGui internals:
  visible window, copied row text, changed input value, filter result state,
  opened dialog, focus, or navigation behavior.
- Exercise the UI through existing controls and dispatch/action paths; do not
  mutate `AppState` or plugin instances from tests.
- Restore reversible state before ending an interactive scenario. Close popups
  and dialogs even on the expected path.
- Keep an engine test independently runnable from the interactive Test Engine
  window. Do not depend on a previous test unless the dependency is explicitly
  supplied inside the scenario.
- Set up every view a scenario needs. Teardown may close the Logs view or
  restore another view state, so reopen required views through the Views menu
  instead of assuming they remain open.
- Treat disabled controls behaviorally: a click must not change state or open a
  dialog. Do not rely on `ImGuiItemFlags_Disabled` as the only assertion.
- When testing repeated records, verify representative content, not only
  count/existence.

## Dynamic UI references

- Use absolute `//Window` references for controls outside the current
  `SetRef()` context.
- Use absolute `//##MainMenuBar/...` references for main-menu items after
  changing `SetRef()`; a relative menu path will be resolved inside the last
  referenced window.
- Prefer stable labels and `$FOCUSED` popup references, but avoid hidden
  `##id` paths when multiple instances exist.
- For generated tabs, rows, color buttons, and icon-only controls, gather item
  lists or use nearby stable geometry instead of guessing global positions.
- Never depend on internal table IDs or active ImGui table pointers. Table
  names and instance layouts can vary with persisted options and window state.
- For virtualized logs, wait for rendered rows and scan a bounded set of visible
  row regions. Confirm a selected row by copying it and checking Dummy payload
  text.
- Select Dummy from the plugin dropdown; do not preload it through
  `plugin_config.json`.
- For filter column selectors, open candidates and detect the expected popup
  option before clicking it.

## Dummy-plugin scenarios

- Verify Dummy's four columns: Timestamp, Channel, Level, Payload.
- Verify at least one actual row, including
  `Dummy log entry number ...`, through rendered UI.
- Configure meaningful filters on real columns:
  - Level equals `error`.
  - Channel equals `Channel1`.
- Create and name separate tabs, assign filter columns and condition text, set
  persistent foreground/background colors, apply filters, exercise per-filter
  next/previous, then disable filters and confirm Apply becomes available.
- Exercise global search with ignore-case, regex, invert, clear, search, next,
  and previous controls.
- Exercise loaded-log Export and verify the export dialog opens and closes.

## Coverage checklist

Add automation for controls introduced in these surfaces:

- Main File/Views menus and disabled actions.
- Logs search combo, toggles, input, submit, clear, and navigation.
- Filter tabs, filters, conditions, colors, selectors, inputs, apply/save,
  import/export, duplication, deletion, and navigation.
- Settings plugin selection, options, themes, numeric controls, and rendering
  toggles.
- Logger level toggles, scope search, scope checkboxes, and enable/disable all.
- Import, export, storage, and plugin file dialogs.
- Every soft-closeable view: close, disappear, reopen from Views, and focus.

## Validation

```sh
cmake -S . -B build-ui -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DBEAVER_ENABLE_IMGUI_TEST_ENGINE=ON
cmake --build build-ui
ctest --test-dir build-ui -R BeaverUIAutomation --output-on-failure
```

Also run each changed scenario directly with `--ui-tests <test-name-filter>` in
a fresh HOME, then run the ordinary Beaver application test suite. For GUI-only
regressions, run the scenario in combined visible/auto-run mode from the
platform asset directory:
`--ui-test-engine --ui-tests <test-name-filter>`. `--ui-tests` filters against
the test name or category separately; use a test-name substring such as
`exercises_search_controls`, not a combined `category/test-name` path. This
combined mode queues the test and exits with its result while exercising the
interactive renderer configuration. Test Engine windows are hidden during the
run so they do not obstruct the application, then reappear afterward. Update
`project/docs/TESTING.md` whenever the UI fixture or test coverage changes.
