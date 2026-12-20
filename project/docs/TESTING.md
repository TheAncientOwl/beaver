# Testing commands

The repository runner builds by default, then runs CTest:

```sh
project/tools/run-tests.sh
```

Use `--no-build` for run/list-only behavior.

## Repository runner

| Purpose | Command |
|---|---|
| Configure Debug/Ninja | `project/tools/run-tests.sh --configure --no-build --list` |
| Build default target and run every configured test | `project/tools/run-tests.sh` |
| List tests | `project/tools/run-tests.sh --no-build --list` |
| Build a target and run tests | `project/tools/run-tests.sh --target <target> <TestName>` |
| Run exact test names | `project/tools/run-tests.sh <TestName1> <TestName2>` |
| Run a CTest label | `project/tools/run-tests.sh --label <label>` |
| Run without rebuilding | `project/tools/run-tests.sh --no-build <TestName>` |

## All Beaver application tests

The application suite target is `unit_tests__beaver_application`.

| Test | Command |
|---|---|
| All Beaver application tests | `project/tools/run-tests.sh -t unit_tests__beaver_application` |
| CalculatesPercentage | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationMathTest.CalculatesPercentage` |
| ZeroTotalReturnsZero | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationMathTest.ZeroTotalReturnsZero` |
| CreatesDefaultTabAndFilter | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDefaultStateTest.CreatesDefaultTabAndFilter` |
| HasIndependentFrontAndBackDefaultBuffers | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDefaultStateTest.HasIndependentFrontAndBackDefaultBuffers` |
| TabImGuiIDUsesNameAndUniqueID | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.TabImGuiIDUsesNameAndUniqueID` |
| FlagsCanBeSetClearedAndCombined | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.FlagsCanBeSetClearedAndCombined` |
| AppStateStartsWithExpectedDefaults | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationStateTest.AppStateStartsWithExpectedDefaults` |
| ReportsSentinelIdentityAndEmptyData | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverSentinelPluginTest.ReportsSentinelIdentityAndEmptyData` |
| NavigationAndImportDoNotProduceLogs | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverSentinelPluginTest.NavigationAndImportDoNotProduceLogs` |
| ConvertsSafeStringViewToNativeStringView | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.ConvertsSafeStringViewToNativeStringView` |
| UniqueIDRoundTripsThroughSafeRepresentation | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.UniqueIDRoundTripsThroughSafeRepresentation` |
| ConvertsColumnDetails | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.ConvertsColumnDetails` |
| ConvertsConditionFlagsAndData | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverAbiAdapterTest.ConvertsConditionFlagsAndData` |
| AddTabCreatesActiveTabFilterAndCondition | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.AddTabCreatesActiveTabFilterAndCondition` |
| RemoveLastTabCreatesReplacement | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.RemoveLastTabCreatesReplacement` |
| DuplicateTabCopiesChildrenWithNewIDs | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.DuplicateTabCopiesChildrenWithNewIDs` |
| AddFilterCreatesDefaultFilterAndCondition | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.AddFilterCreatesDefaultFilterAndCondition` |
| NoneActionDoesNotModifyState | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.NoneActionDoesNotModifyState` |
| AddTabMarksFiltersUnsavedAndUnapplied | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverFilterActionRegressionTest.AddTabMarksFiltersUnsavedAndUnapplied` |
| MergeRangesOrdersOverlapsAndAdjacentRanges | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverLogsTableActionTest.MergeRangesOrdersOverlapsAndAdjacentRanges` |
| MergeRangesHandlesEmptyInput | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverLogsTableActionTest.MergeRangesHandlesEmptyInput` |
| MergeRangesHandlesNestedRanges | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverLogsTableActionTest.MergeRangesHandlesNestedRanges` |
| UpsertsImportedLogsByPath | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.UpsertsImportedLogsByPath` |
| RemovesOnlyMatchingImportedLog | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.RemovesOnlyMatchingImportedLog` |
| JoinsLogRowFieldsWithSpaces | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationDataTest.JoinsLogRowFieldsWithSpaces` |
| RoundTripsTabWithNewIDs | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationFilterSerializationTest.RoundTripsTabWithNewIDs` |
| RejectsInvalidTab | `project/tools/run-tests.sh -t unit_tests__beaver_application BeaverApplicationFilterSerializationTest.RejectsInvalidTab` |

## RegexTaggedTextFile plugin suites

| Suite | Build target(s) | Run command |
|---|---|---|
| RegexTaggedTextFile logs integration | `test__beaver_logs_plugin__regex_tagged_text_file` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__regex_tagged_text_file` |
| RegexTaggedTextFile SQLite unit tests | `unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage` | `project/tools/run-tests.sh -t unit_tests__beaver_logs_plugin__regex_tagged_text_file_sqlite_storage` |

The `-t` form builds that target, then CTest runs test names associated with
the target. If CMake's target is not configured in the active build, configure
the relevant build and verify the target with `cmake --build build --target-help`.

The integration target also covers cached storage reloads, deletion, configuration
round-tripping, and the common logs-plugin wrapper contract. Use
`project/tools/run-tests.sh --no-build --list` as the source of truth for the
currently configured test names.

## Raw CMake/CTest commands

| Purpose | Command |
|---|---|
| Configure Debug/Ninja | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug` |
| Build everything | `cmake --build build` |
| Run every configured test | `ctest --test-dir build --output-on-failure` |
| List every configured test | `ctest --test-dir build -N` |
| All Beaver tests | `ctest --test-dir build -R '^Beaver' --output-on-failure` |
| RegexTaggedTextFile integration | `ctest --test-dir build -R 'RegexTaggedTextFile_LogsPluginWrapper' --output-on-failure` |
| RegexTaggedTextFile SQLite unit tests | `ctest --test-dir build -R '^RegexTaggedTextFile_SQLiteStorageTest\\.' --output-on-failure` |
