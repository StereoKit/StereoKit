// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

// Headless native test runner for StereoKit's C API. Each suite
// self-initializes StereoKit in offscreen mode and returns its failure count,
// so this doubles as a CI gate. New native suites get one line in main.
//
// No arguments runs every test suite; a flag opts just that suite in (and
// flags combine). The benchmark is a measurement, not a test, so it's opt-in.

#include "audio_tests.h"
#include "asset_tests.h"
#include "sh_tests.h"
#include "texcompress_tests.h"
#include "spatial_tests.h"
#include "tex_tests.h"
#include "future_tests.h"
#include "vert_tests.h"
#include "frustum_tests.h"
#include "robust_tests.h"
#include "material_tests.h"

#include <stdio.h>
#include <string.h>

static bool has_flag(int argc, char** argv, const char* flag) {
	for (int i = 1; i < argc; i++)
		if (strcmp(argv[i], flag) == 0)
			return true;
	return false;
}

static int flag_index(int argc, char** argv, const char* flag) {
	for (int i = 1; i < argc; i++)
		if (strcmp(argv[i], flag) == 0)
			return i;
	return -1;
}

int main(int argc, char* argv[]) {
	bool all      = argc <= 1;
	int  failures = 0;

	if (all || has_flag(argc, argv, "-audiotest"))       failures += audio_tests_run();
	if (all || has_flag(argc, argv, "-audiostress"))     failures += audio_stress_run();
	if (all || has_flag(argc, argv, "-assettest"))       failures += asset_tests_run();
	if (all || has_flag(argc, argv, "-shtest"))          failures += sh_tests_run();
	if (all || has_flag(argc, argv, "-texcompresstest")) failures += texcompress_tests_run();
	if (all || has_flag(argc, argv, "-spatialtest"))     failures += spatial_tests_run();
	if (all || has_flag(argc, argv, "-textest"))         failures += tex_tests_run();
	if (all || has_flag(argc, argv, "-futuretest"))      failures += future_tests_run();
	if (all || has_flag(argc, argv, "-verttest"))        failures += vert_tests_run();
	if (all || has_flag(argc, argv, "-frustumtest"))     failures += frustum_tests_run();
	if (all || has_flag(argc, argv, "-robusttest"))      failures += robust_tests_run();
	if (all || has_flag(argc, argv, "-materialtest"))    failures += material_tests_run();

	if (has_flag(argc, argv, "-audiobench")) failures += audio_bench_run();
	if (has_flag(argc, argv, "-vertbench"))  failures += vert_bench_run();

	int render_at = flag_index(argc, argv, "-audiorender");
	if (render_at >= 0) {
		const char* dir  = render_at + 1 < argc ? argv[render_at + 1] : ".";
		const char* ambi = render_at + 2 < argc ? argv[render_at + 2] : nullptr;
		failures += audio_render_run(dir, ambi);
	}

	printf("=== SKTests: %d total failure(s) ===\n", failures);
	return failures;
}
