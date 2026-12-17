#pragma once

// Vertex format conversion and mesh storage tests, run with
// `SKTests -verttest`. Returns 0 on success, the failed check count
// otherwise.
int vert_tests_run();
// Times the vert_t conversion against a plain memcpy, run with
// `SKTests -vertbench`. A measurement rather than a test, it always returns 0.
int vert_bench_run();
