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

## All plugin suites available in the repository

| Suite | Build target(s) | Run command |
|---|---|---|
| V1 logs integration | `test__beaver_logs_plugin__text__regex_tags__v1` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v1` |
| V2 logs integration | `test__beaver_logs_plugin__text__regex_tags__v2` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v2` |
| V3 logs integration | `test__beaver_logs_plugin__text__regex_tags__v3` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v3` |
| V4 logs integration | `test__beaver_logs_plugin__text__regex_tags__v4` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v4` |
| V5 logs integration | `test__beaver_logs_plugin__text__regex_tags__v5` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v5` |
| V6 logs integration | `test__beaver_logs_plugin__text__regex_tags__v6` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v6` |
| V7 logs integration | `test__beaver_logs_plugin__text__regex_tags__v7` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v7` |
| V7 unit tests | `unit_tests__beaver_logs_plugin__text__regex_tags__v7` | `project/tools/run-tests.sh -t unit_tests__beaver_logs_plugin__text__regex_tags__v7` |
| V8 logs integration | `test__beaver_logs_plugin__text__regex_tags__v8` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v8` |
| V8 SQLite unit tests | `unit_tests__beaver_logs_plugin__text__regex_tags__v8_sqlite_storage` | `project/tools/run-tests.sh -t unit_tests__beaver_logs_plugin__text__regex_tags__v8_sqlite_storage` |
| V9 logs integration | `test__beaver_logs_plugin__text__regex_tags__v9` | `project/tools/run-tests.sh -t test__beaver_logs_plugin__text__regex_tags__v9` |
| V9 SQLite unit tests | `unit_tests__beaver_logs_plugin__text__regex_tags__v9_sqlite_storage` | `project/tools/run-tests.sh -t unit_tests__beaver_logs_plugin__text__regex_tags__v9_sqlite_storage` |

The `-t` form builds that target, then CTest runs test names associated with
the target. If CMake's target is not configured in the active build, configure
the relevant build and verify the target with `cmake --build build --target-help`.

## Raw CMake/CTest commands

| Purpose | Command |
|---|---|
| Configure Debug/Ninja | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug` |
| Build everything | `cmake --build build` |
| Run every configured test | `ctest --test-dir build --output-on-failure` |
| List every configured test | `ctest --test-dir build -N` |
| All Beaver tests | `ctest --test-dir build -R '^Beaver' --output-on-failure` |
| V9 integration | `ctest --test-dir build -R 'Text_RegexTags_V9_LogsPluginWrapper' --output-on-failure` |
| V9 SQLite unit tests | `ctest --test-dir build -R '^Text_RegexTags_V9_SQLiteStorageTest\\.' --output-on-failure` |
| V1-V6 integration | `ctest --test-dir build -R 'Text_RegexTags_V[1-6]' --output-on-failure` |
| V7 tests | `ctest --test-dir build -R 'RegexTags_V7|V7_' --output-on-failure` |
| V8 integration/unit | `ctest --test-dir build -R 'RegexTags_V8|V8_' --output-on-failure` |
