# Testing commands

The repository runner builds by default, then runs CTest:

```sh
project/tools/run-tests.sh
```

Use `--no-build` for run/list-only behavior.

## Repository runner

| Purpose                                            | Command                                                    |
| -------------------------------------------------- | ---------------------------------------------------------- |
| Configure Debug/Ninja                              | `project/tools/run-tests.sh --configure --no-build --list` |
| Build default target and run every configured test | `project/tools/run-tests.sh`                               |
| List tests                                         | `project/tools/run-tests.sh --no-build --list`             |
| Build a target and run tests                       | `project/tools/run-tests.sh --target <target> <TestName>`  |
| Run exact test names                               | `project/tools/run-tests.sh <TestName1> <TestName2>`       |
| Run a CTest label                                  | `project/tools/run-tests.sh --label <label>`               |
| Run without rebuilding                             | `project/tools/run-tests.sh --no-build <TestName>`         |

## All Beaver application tests

The application suite target is `unit_tests__beaver_application`.

| Test                                        | Command                                                                                                                                   |
| ------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------- |
| All Beaver application tests                | `project/tools/run-tests.sh -t unit_tests__beaver_application`                                                                            |
| CalculatesPercentage                        | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationMathTest.CalculatesPercentage`                             |
| ZeroTotalReturnsZero                        | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationMathTest.ZeroTotalReturnsZero`                             |
| CreatesDefaultTabAndFilter                  | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDefaultStateTest.CreatesDefaultTabAndFilter`               |
| HasIndependentFrontAndBackDefaultBuffers    | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDefaultStateTest.HasIndependentFrontAndBackDefaultBuffers` |
| TabImGuiIDUsesNameAndUniqueID               | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.TabImGuiIDUsesNameAndUniqueID`                    |
| FlagsCanBeSetClearedAndCombined             | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.FlagsCanBeSetClearedAndCombined`                  |
| AppStateStartsWithExpectedDefaults          | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationStateTest.AppStateStartsWithExpectedDefaults`              |
| ReportsSentinelIdentityAndEmptyData         | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverSentinelPluginTest.ReportsSentinelIdentityAndEmptyData`               |
| NavigationAndImportDoNotProduceLogs         | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverSentinelPluginTest.NavigationAndImportDoNotProduceLogs`               |
| ConvertsSafeStringViewToNativeStringView    | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.ConvertsSafeStringViewToNativeStringView`              |
| UniqueIDRoundTripsThroughSafeRepresentation | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.UniqueIDRoundTripsThroughSafeRepresentation`           |
| ConvertsColumnDetails                       | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.ConvertsColumnDetails`                                 |
| ConvertsConditionFlagsAndData               | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.ConvertsConditionFlagsAndData`                         |
| AddTabCreatesActiveTabFilterAndCondition    | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.AddTabCreatesActiveTabFilterAndCondition`  |
| RemoveLastTabCreatesReplacement             | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.RemoveLastTabCreatesReplacement`           |
| DuplicateTabCopiesChildrenWithNewIDs        | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.DuplicateTabCopiesChildrenWithNewIDs`      |
| AddFilterCreatesDefaultFilterAndCondition   | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.AddFilterCreatesDefaultFilterAndCondition` |
| NoneActionDoesNotModifyState                | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.NoneActionDoesNotModifyState`              |
| AddTabMarksFiltersUnsavedAndUnapplied       | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.AddTabMarksFiltersUnsavedAndUnapplied`     |
| MergeRangesOrdersOverlapsAndAdjacentRanges  | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverLogsTableActionTest.MergeRangesOrdersOverlapsAndAdjacentRanges`       |
| MergeRangesHandlesEmptyInput                | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverLogsTableActionTest.MergeRangesHandlesEmptyInput`                     |
| MergeRangesHandlesNestedRanges              | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverLogsTableActionTest.MergeRangesHandlesNestedRanges`                   |
| UpsertsImportedLogsByPath                   | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.UpsertsImportedLogsByPath`                        |
| RemovesOnlyMatchingImportedLog              | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.RemovesOnlyMatchingImportedLog`                   |
| JoinsLogRowFieldsWithSpaces                 | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.JoinsLogRowFieldsWithSpaces`                      |
| RoundTripsTabWithNewIDs                     | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationFilterSerializationTest.RoundTripsTabWithNewIDs`           |
| RejectsInvalidTab                           | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationFilterSerializationTest.RejectsInvalidTab`                 |

## RegexTaggedTextFile plugin suites

| Suite                                 | Build target(s)                                                         | Run command                                                                                           |
| ------------------------------------- | ----------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------- |
| RegexTaggedTextFile logs integration  | `test__beaver_logs_plugin__regex_tagged_text_file`                      | `project/tools/run-tests.sh -t test__beaver_logs_plugin__regex_tagged_text_file`                      |
| RegexTaggedTextFile SQLite unit tests | `unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage` | `project/tools/run-tests.sh -t unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage` |

The `-t` form builds that target, then CTest runs test names associated with
the target. If CMake's target is not configured in the active build, configure
the relevant build and verify the target with `cmake --build build --target-help`.

The integration target also covers cached storage reloads, deletion, configuration
round-tripping, and the common logs-plugin wrapper contract. Use
`project/tools/run-tests.sh --no-build --list` as the source of truth for the
currently configured test names.

## Raw CMake/CTest commands

| Purpose                               | Command                                                                                     |
| ------------------------------------- | ------------------------------------------------------------------------------------------- |
| Configure Debug/Ninja                 | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug`                                     |
| Build everything                      | `cmake --build build`                                                                       |
| Run every configured test             | `ctest --test-dir build --output-on-failure`                                                |
| List every configured test            | `ctest --test-dir build -N`                                                                 |
| All Beaver tests                      | `ctest --test-dir build -R '^Beaver' --output-on-failure`                                   |
| RegexTaggedTextFile integration       | `ctest --test-dir build -R 'RegexTaggedTextFile_LogsPluginWrapper' --output-on-failure`     |
| RegexTaggedTextFile SQLite unit tests | `ctest --test-dir build -R '^RegexTaggedTextFile_SQLiteStorageTest\\.' --output-on-failure` |

## Dear ImGui UI automation

UI automation is disabled in ordinary builds. Configure a separate opt-in build:

```sh
cmake -S . -B build-ui -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DBEAVER_ENABLE_IMGUI_TEST_ENGINE=ON
cmake --build build-ui
ctest --test-dir build-ui -R BeaverUIAutomation --output-on-failure
```

The configured CTest launches Beaver with `--ui-tests beaver`, waits for the
selected tests, and propagates a failed test as a non-zero process exit code.
The CTest limit and the Test Engine's emergency application watchdog are both
300 seconds, allowing slower software-rendered Windows runs to finish while
still bounding a hung run.
GitHub Actions runs this CTest fixture in dedicated Ubuntu, macOS, and Windows
jobs. Ubuntu uses Xvfb and Mesa's software Vulkan driver; Windows uses Chrome's
SwiftShader Vulkan driver loaded directly as `vulkan-1.dll`.
The fixture launches Beaver from the platform's asset directory so its bundled
fonts and icons resolve consistently.
CTest uses `build-ui/ui-test-home` as an isolated home directory so saved Beaver
state does not affect the results. It installs the Dummy logs plugin into the
isolated plugin directory; the UI suite selects it through Settings and removes
the isolated home after the run. It
provides 1,000 deterministic rows and real Timestamp, Channel, Level, and
Payload columns. The suite copies a rendered Dummy row to verify real table
data, configures and applies an Errors filter plus a Channel 1 tab, edits
foreground/background colors, checks apply/disable filter state, runs filter and
global next/previous navigation and verifies matches just beyond the visible-row
boundary can be copied after navigation without scrolling for already-visible
matches, exercises loaded-log Export, adds filters and
conditions, exercises filter save/import/export dialogs, theme and logger
controls, and close/reopen/focus lifecycles for every view. There are 19
registered scenarios.

Filter scenarios recreate the exact default tab after each run. Scenarios
unload the test plugin, clear log searches, restore logger/options controls, and
close test dialogs in teardown; theme scenarios remove their temporary theme
and restore the original sizes and rendering controls. This makes scenario
order irrelevant and leaves the interactive app in its default test state.
Scenarios that need the Logs view reopen it during setup, so they also work
when launched manually after another scenario's teardown.
When the engine is launched interactively without `--ui-test-home`, Beaver
creates a temporary home, stages the Dummy plugin there, and removes that home
when the application exits. This keeps interactive runs isolated from the
user's saved filters, plugin selection, themes, and imported-log history.
The Test Engine windows are hidden while a scenario is running so they cannot
cover the application UI being automated; they reappear when the run finishes.

Use the platform executable directly for interactive test selection:

- macOS: `build-ui/bin/beaver.app/Contents/MacOS/beaver --ui-test-engine`
- Linux: `build-ui/bin/beaver --ui-test-engine`
- Windows: `build-ui/bin/beaver.exe --ui-test-engine`

To run an individual scenario automatically while keeping the Test Engine
windows visible, combine `--ui-test-engine` with `--ui-tests` and the scenario
filter. For example:

```sh
cd build-ui/bin/beaver.app/Contents/Resources
../MacOS/beaver --ui-test-engine --ui-tests exercises_search_controls
```
