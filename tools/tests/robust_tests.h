#pragma once

// Malformed input and API misuse tests, run with `SKTests -robusttest`. Each
// check feeds StereoKit something broken and expects it to fail cleanly, so
// the suite is most useful under ASan. Returns the number of failed checks.
int robust_tests_run();
