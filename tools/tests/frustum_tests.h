#pragma once

// Pure frustum and multi-view FOV math tests, run with `SKTests -frustumtest`.
// Needs no StereoKit init; returns 0 on success, the failed check count otherwise.
int frustum_tests_run();
