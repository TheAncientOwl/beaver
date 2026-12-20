# Project Tools

## Test runner

Use `project/tools/run-tests.sh` to configure/build and run CTest tests by exact
name. The script resolves paths relative to the repository, even when invoked
from another directory.

| Purpose | Command |
|---|---|
| Build default target and run all tests | `project/tools/run-tests.sh` |
| List all configured tests (without building) | `project/tools/run-tests.sh --no-build --list` |
| Configure Debug with Ninja when available | `project/tools/run-tests.sh --configure --no-build --list` |
| Build Beaver application tests and run one | `project/tools/run-tests.sh --target unit_tests__beaver_application BeaverApplicationMathTest.CalculatesPercentage` |
| Run one Beaver test | `project/tools/run-tests.sh BeaverApplicationMathTest.CalculatesPercentage` |
| Run several exact test names | `project/tools/run-tests.sh BeaverApplicationMathTest.CalculatesPercentage BeaverApplicationMathTest.ZeroTotalReturnsZero` |
| Run a CTest label | `project/tools/run-tests.sh --label beaver-application` |
| Use a different build directory | `project/tools/run-tests.sh -d build-local --configure --no-build --list` |

The runner's `--build` flag builds the default target. `--target <target>` is
repeatable and implies `--build`; test names remain exact CTest names. With no
test name or label, the runner executes every configured test. Configuration is
automatic when the selected build directory has no `CMakeCache.txt`.