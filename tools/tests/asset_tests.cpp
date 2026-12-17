// SPDX-License-Identifier: MIT
// The authors below grant copyright rights under the MIT license:
// Copyright (c) 2026 Nick Klingensmith

#include "asset_tests.h"

#include <stereokit.h>

// Internal headers, reached through StereoKitC's public include root. The
// synthetic tasks here give controlled timing that real file loads can't.
#include <asset_types/assets.h>
#include <libraries/atomic_util.h>
#include <libraries/array.h>

#include <stdio.h>
#include <string.h>
#include <limits.h>

#if defined(_WIN32)
#include <windows.h>
static void ast_sleep_ms(int32_t ms) { Sleep(ms); }
#else
#include <unistd.h>
#include <pthread.h>
static void ast_sleep_ms(int32_t ms) { usleep(ms * 1000); }
#endif

using namespace sk;

///////////////////////////////////////////

static int ast_failures = 0;

#define AST_CHECK(condition, description) do { \
	if (condition) { log_infof("[asset_test] pass: %s", description); } \
	else           { log_errf ("[asset_test] FAIL: %s", description); ast_failures += 1; } \
	} while (0)

///////////////////////////////////////////

// Shared between the test's thread and task actions on asset threads.
// dep_state_at_run snapshots the dependency the moment the action runs.
struct ast_ctx_t {
	asset_header_t* dep;             // dependency observed by the action
	int32_t         started;         // times ast_action_load_slow began
	int32_t         ran;             // times the action executed
	int32_t         failed;          // times on_failure executed
	int32_t         freed;           // times free_data executed
	int32_t         hold;            // ast_action_hold spins until set
	int32_t         timed_out;       // ast_action_hold gave up waiting
	int32_t         dep_state_at_run;
};

static asset_header_t* ast_header(tex_t tex) { return (asset_header_t*)tex; }

///////////////////////////////////////////

static asset_action_result_ ast_action_load(asset_task_t*, asset_header_t* asset, void* data) {
	ast_ctx_t* ctx = (ast_ctx_t*)data;
	if (ctx->dep != nullptr)
		atomic_store_i32(&ctx->dep_state_at_run, ctx->dep->state);
	asset->state = asset_state_loaded;
	atomic_increment(&ctx->ran);
	return asset_action_done;
}

static asset_action_result_ ast_action_load_slow(asset_task_t* task, asset_header_t* asset, void* data) {
	atomic_increment(&((ast_ctx_t*)data)->started);
	ast_sleep_ms(100);
	return ast_action_load(task, asset, data);
}

static asset_action_result_ ast_action_meta(asset_task_t*, asset_header_t* asset, void*) {
	asset->state = asset_state_loaded_meta;
	return asset_action_done;
}

// Parks the dependency's task mid-load so a test can assert its dependents
// ran at loaded_meta. Times out rather than hanging the suite on a bug.
static asset_action_result_ ast_action_hold(asset_task_t* task, asset_header_t* asset, void* data) {
	ast_ctx_t* ctx    = (ast_ctx_t*)data;
	int32_t    waited = 0;
	while (atomic_load_i32_acq(&ctx->hold) == 0 && waited < 5000) {
		ast_sleep_ms(1);
		waited += 1;
	}
	if (waited >= 5000)
		atomic_store_i32_rel(&ctx->timed_out, 1);
	return ast_action_load(task, asset, data);
}

static asset_action_result_ ast_action_fail(asset_task_t*, asset_header_t*, void*) {
	return asset_action_fail;
}

static void ast_on_failure(asset_header_t* asset, void* data) {
	asset->state = asset_state_error;
	atomic_increment(&((ast_ctx_t*)data)->failed);
}

static void ast_free_data(asset_header_t*, void* data) {
	atomic_increment(&((ast_ctx_t*)data)->freed);
}

///////////////////////////////////////////

static void ast_add_task(tex_t asset, ast_ctx_t* ctx, const asset_action_t* actions, int32_t action_count, tex_t depends_on, asset_state_ depends_state) {
	asset_task_t task  = {};
	task.asset         = ast_header(asset);
	task.load_data     = ctx;
	task.free_data     = ast_free_data;
	task.on_failure    = ast_on_failure;
	task.actions       = (asset_action_t*)actions;
	task.action_count  = action_count;
	task.priority      = 10;
	task.sort          = asset_sort(10, 0);
	task.depends_on    = depends_on ? ast_header(depends_on) : nullptr;
	task.depends_state = depends_state;
	assets_add_task(task);
}

///////////////////////////////////////////

static void ast_on_load_noop(mesh_t, void*) {}

///////////////////////////////////////////

// Waits for a cross-thread counter to reach `target`, pumping the main
// thread's asset step (on_load events, wake-up backstop) like a frame loop.
static bool ast_wait(volatile int32_t* counter, int32_t target, int32_t timeout_ms) {
	int32_t waited = 0;
	while (atomic_load_i32_acq(counter) < target && waited < timeout_ms) {
		sk_step(nullptr);
		ast_sleep_ms(1);
		waited += 1;
	}
	return atomic_load_i32_acq(counter) >= target;
}

///////////////////////////////////////////

static void ast_test_auto_id_unique() {
	tex_t a = tex_create(tex_type_image, tex_format_rgba32);
	tex_t b = tex_create(tex_type_image, tex_format_rgba32);
	tex_release(a);
	tex_t c = tex_create(tex_type_image, tex_format_rgba32);

	AST_CHECK(strcmp(tex_get_id(b), tex_get_id(c)) != 0, "auto id not reused after a destroy");

	tex_t found = tex_find(tex_get_id(c));
	AST_CHECK(found == c, "find by auto id returns the right asset");

	tex_release(found);
	tex_release(b);
	tex_release(c);
}

///////////////////////////////////////////

static void ast_test_dep_satisfied() {
	tex_t dep       = tex_create(tex_type_image, tex_format_rgba32);
	tex_t dependent = tex_create(tex_type_image, tex_format_rgba32);
	ast_header(dep)->state = asset_state_loaded;

	static const asset_action_t actions[] = { { ast_action_load } };
	ast_ctx_t ctx = {};
	ctx.dep = ast_header(dep);
	ast_add_task(dependent, &ctx, actions, 1, dep, asset_state_loaded);

	AST_CHECK(ast_wait(&ctx.ran, 1, 3000),                         "pre-satisfied dependency runs immediately");
	AST_CHECK(ctx.dep_state_at_run >= asset_state_loaded,          "pre-satisfied dependency was loaded at run");
	AST_CHECK(ast_header(dependent)->state == asset_state_loaded,  "dependent reached loaded");

	tex_release(dep);
	tex_release(dependent);
}

///////////////////////////////////////////

static void ast_test_dep_completes_later() {
	tex_t dep       = tex_create(tex_type_image, tex_format_rgba32);
	tex_t dependent = tex_create(tex_type_image, tex_format_rgba32);
	ast_header(dep)->state = asset_state_loading;

	// The dependent is queued first, and must wait on the slow dependency.
	static const asset_action_t dependent_actions[] = { { ast_action_load } };
	static const asset_action_t dep_actions[]       = { { ast_action_load_slow } };
	ast_ctx_t dependent_ctx = {};
	ast_ctx_t dep_ctx       = {};
	dependent_ctx.dep = ast_header(dep);
	ast_add_task(dependent, &dependent_ctx, dependent_actions, 1, dep, asset_state_loaded);
	ast_add_task(dep,       &dep_ctx,       dep_actions,       1, nullptr, asset_state_none);

	AST_CHECK(ast_wait(&dependent_ctx.ran, 1, 3000),                  "dependent runs after dependency completes");
	AST_CHECK(dependent_ctx.dep_state_at_run >= asset_state_loaded,   "dependency was loaded when dependent ran");

	tex_release(dep);
	tex_release(dependent);
}

///////////////////////////////////////////

static void ast_test_dep_errors() {
	tex_t dep       = tex_create(tex_type_image, tex_format_rgba32);
	tex_t dependent = tex_create(tex_type_image, tex_format_rgba32);
	ast_header(dep)->state = asset_state_loading;

	static const asset_action_t dependent_actions[] = { { ast_action_load } };
	static const asset_action_t dep_actions[]       = { { ast_action_fail } };
	ast_ctx_t dependent_ctx = {};
	ast_ctx_t dep_ctx       = {};
	dependent_ctx.dep = ast_header(dep);
	ast_add_task(dependent, &dependent_ctx, dependent_actions, 1, dep, asset_state_loaded);
	ast_add_task(dep,       &dep_ctx,       dep_actions,       1, nullptr, asset_state_none);

	AST_CHECK(ast_wait(&dependent_ctx.failed, 1, 3000),              "errored dependency fires dependent's on_failure");
	AST_CHECK(atomic_load_i32_acq(&dependent_ctx.ran) == 0,          "errored dependency never runs the action");
	AST_CHECK(ast_header(dependent)->state == asset_state_error,     "on_failure owned the dependent's state");

	tex_release(dep);
	tex_release(dependent);
}

///////////////////////////////////////////

static void ast_test_dep_meta() {
	tex_t dep       = tex_create(tex_type_image, tex_format_rgba32);
	tex_t dependent = tex_create(tex_type_image, tex_format_rgba32);
	ast_header(dep)->state = asset_state_loading;

	// The dependency parks after publishing meta, so the dependent can only
	// pass this test by running in that window.
	static const asset_action_t dependent_actions[] = { { ast_action_load } };
	static const asset_action_t dep_actions[] = { { ast_action_meta }, { ast_action_hold } };
	ast_ctx_t dependent_ctx = {};
	ast_ctx_t dep_ctx       = {};
	dependent_ctx.dep = ast_header(dep);
	ast_add_task(dependent, &dependent_ctx, dependent_actions, 1, dep, asset_state_loaded_meta);
	ast_add_task(dep,       &dep_ctx,       dep_actions,       2, nullptr, asset_state_none);

	bool ran_at_meta = ast_wait(&dependent_ctx.ran, 1, 3000);
	AST_CHECK(ran_at_meta,                                                  "meta dependency releases dependent at loaded_meta");
	AST_CHECK(dependent_ctx.dep_state_at_run == asset_state_loaded_meta,    "dependency was exactly loaded_meta at run");

	atomic_store_i32_rel(&dep_ctx.hold, 1);
	AST_CHECK(ast_wait(&dep_ctx.ran, 1, 6000),                              "held dependency finishes after release");
	// A timeout here means starvation, and explains an exact-state failure
	// above as the machine's fault rather than the scheduler's.
	AST_CHECK(atomic_load_i32_acq(&dep_ctx.timed_out) == 0,                 "hold released before its timeout");

	tex_release(dep);
	tex_release(dependent);
}

///////////////////////////////////////////

static void ast_test_many_dependents() {
	const int32_t count = 8;

	tex_t dep = tex_create(tex_type_image, tex_format_rgba32);
	ast_header(dep)->state = asset_state_loading;

	// Half gate on meta, half on loaded; the dependency publishes meta then
	// dawdles to loaded. Worker scheduling supplies the completion order.
	static const asset_action_t dependent_actions[] = { { ast_action_load } };
	static const asset_action_t dep_actions[] = { { ast_action_meta }, { ast_action_load_slow } };
	tex_t     dependents[count];
	ast_ctx_t ctxs      [count] = {};
	for (int32_t i = 0; i < count; i++) {
		dependents[i] = tex_create(tex_type_image, tex_format_rgba32);
		ctxs      [i] = {};
		ctxs      [i].dep = ast_header(dep);
		ast_add_task(dependents[i], &ctxs[i], dependent_actions, 1, dep, (i & 1) ? asset_state_loaded : asset_state_loaded_meta);
	}
	ast_ctx_t dep_ctx = {};
	ast_add_task(dep, &dep_ctx, dep_actions, 2, nullptr, asset_state_none);

	bool all_ran    = true;
	bool all_gated  = true;
	for (int32_t i = 0; i < count; i++) {
		if (!ast_wait(&ctxs[i].ran, 1, 3000)) { all_ran = false; break; }
		asset_state_ needed = (i & 1) ? asset_state_loaded : asset_state_loaded_meta;
		if (ctxs[i].dep_state_at_run < needed) all_gated = false;
	}
	AST_CHECK(all_ran,   "all dependents on one asset ran");
	AST_CHECK(all_gated, "every dependent saw at least its gate state");

	tex_release(dep);
	for (int32_t i = 0; i < count; i++)
		tex_release(dependents[i]);
}

///////////////////////////////////////////

// A dependency at asset_state_none has no load in flight, so nothing will
// ever advance it. The gate must fail open, not stall the task forever.
static void ast_test_dep_never_loading() {
	tex_t dep       = tex_create(tex_type_image, tex_format_rgba32);
	tex_t dependent = tex_create(tex_type_image, tex_format_rgba32);

	static const asset_action_t actions[] = { { ast_action_load } };
	ast_ctx_t ctx = {};
	ctx.dep = ast_header(dep);
	ast_add_task(dependent, &ctx, actions, 1, dep, asset_state_loaded);

	AST_CHECK(ast_wait(&ctx.failed, 1, 3000),               "never-loading dependency fails the dependent promptly");
	AST_CHECK(atomic_load_i32_acq(&ctx.ran) == 0,           "never-loading dependency skips the action");

	// The public shape of the same bug: an empty tex spritized, then the
	// idiomatic wait-for-everything call. Both used to hang forever.
	sprite_t sprite = sprite_create(dep, sprite_type_single, "default");
	assets_block_for_priority(INT_MAX);
	AST_CHECK(((asset_header_t*)sprite)->state == asset_state_loaded, "sprite on an empty tex still reaches loaded");

	sprite_release(sprite);
	tex_release(dep);
	tex_release(dependent);
}

///////////////////////////////////////////

static void ast_test_self_dependency() {
	tex_t tex = tex_create(tex_type_image, tex_format_rgba32);

	// The guard logs an error, drops the dependency, and runs the task
	// ungated, so the log_err below this is expected output.
	static const asset_action_t actions[] = { { ast_action_load } };
	ast_ctx_t ctx = {};
	ast_add_task(tex, &ctx, actions, 1, tex, asset_state_loaded);

	AST_CHECK(ast_wait(&ctx.ran, 1, 3000),                  "self-dependency is dropped and the task runs");
	AST_CHECK(ast_header(tex)->state == asset_state_loaded, "self-dependent task completed normally");

	tex_release(tex);
}

///////////////////////////////////////////

// tex_set_colors from a thread StereoKit doesn't know about exercises
// assets_execute_blocking's queue-and-wait path, other threads run it inline.
struct ast_foreign_t {
	tex_t   tex;
	int32_t done;
};
static void ast_foreign_body(void* arg) {
	ast_foreign_t* job = (ast_foreign_t*)arg;
	color32 colors[16 * 16];
	for (int32_t i = 0; i < 16 * 16; i++)
		colors[i] = color32{ 255, 0, 255, 255 };
	tex_set_colors(job->tex, 16, 16, colors, tex_data_blocking | tex_data_compress_none);
	atomic_store_i32_rel(&job->done, 1);
}
#if defined(_WIN32)
typedef HANDLE ast_thread_t;
static DWORD WINAPI ast_foreign_entry(LPVOID arg) { ast_foreign_body(arg); return 0; }
static ast_thread_t ast_foreign_start(void* arg) {
	return CreateThread(nullptr, 0, ast_foreign_entry, arg, 0, nullptr);
}
static void ast_foreign_join(ast_thread_t thread) {
	WaitForSingleObject(thread, INFINITE);
	CloseHandle(thread);
}
#else
typedef pthread_t ast_thread_t;
static void* ast_foreign_entry(void* arg) { ast_foreign_body(arg); return nullptr; }
static ast_thread_t ast_foreign_start(void* arg) {
	pthread_t thread;
	pthread_create(&thread, nullptr, ast_foreign_entry, arg);
	return thread;
}
static void ast_foreign_join(ast_thread_t thread) { pthread_join(thread, nullptr); }
#endif

static void ast_test_blocking_job_foreign_thread() {
	ast_foreign_t job = {};
	job.tex = tex_create(tex_type_image, tex_format_rgba32);

	// Watchdog wait before the join: a hang here becomes a labeled failure
	// instead of a stuck suite, at the cost of leaking the thread and tex.
	ast_thread_t thread = ast_foreign_start(&job);
	bool         done   = ast_wait(&job.done, 1, 10000);
	AST_CHECK(done, "blocking job from a foreign thread completes");
	if (!done) return;

	ast_foreign_join(thread);
	AST_CHECK(tex_get_width(job.tex) == 16 && tex_get_height(job.tex) == 16, "foreign thread set applied");
	AST_CHECK(ast_header(job.tex)->state >= asset_state_loaded,              "foreign thread set left the texture loaded");
	tex_release(job.tex);
}

///////////////////////////////////////////

// A cooperative slice reports continue until its work runs out, and the
// scheduler re-runs it without advancing the action index.
static asset_action_result_ ast_action_sliced(asset_task_t*, asset_header_t* asset, void* data) {
	ast_ctx_t* ctx = (ast_ctx_t*)data;
	if (atomic_increment(&ctx->ran) < 3)
		return asset_action_continue;
	asset->state = asset_state_loaded;
	return asset_action_done;
}

static void ast_test_sliced_action() {
	tex_t tex = tex_create(tex_type_image, tex_format_rgba32);

	static const asset_action_t actions[] = { { ast_action_sliced } };
	ast_ctx_t ctx = {};
	ast_add_task(tex, &ctx, actions, 1, nullptr, asset_state_none);

	AST_CHECK(ast_wait(&ctx.ran, 3, 3000),                  "sliced action runs until its work is done");
	AST_CHECK(ast_header(tex)->state == asset_state_loaded, "sliced action completed the asset");

	tex_release(tex);
}

///////////////////////////////////////////

// First run parks on a wait and publishes its id through ctx->hold; the
// signal re-runs the same action, which completes.
static asset_action_result_ ast_action_parks(asset_task_t* task, asset_header_t* asset, void* data) {
	ast_ctx_t* ctx = (ast_ctx_t*)data;
	if (atomic_increment(&ctx->ran) == 1) {
		atomic_store_i32_rel(&ctx->hold, (int32_t)assets_task_wait_prepare(task));
		return asset_action_wait;
	}
	asset->state = asset_state_loaded;
	return asset_action_done;
}

static void ast_test_wait_signal() {
	tex_t tex = tex_create(tex_type_image, tex_format_rgba32);

	static const asset_action_t actions[] = { { ast_action_parks } };
	ast_ctx_t ctx = {};
	ast_add_task(tex, &ctx, actions, 1, nullptr, asset_state_none);

	AST_CHECK(ast_wait(&ctx.ran, 1, 3000), "waiting action ran once");

	// A parked task must not re-run on its own; pump a while to prove it
	for (int32_t i = 0; i < 50; i++) { sk_step(nullptr); ast_sleep_ms(1); }
	AST_CHECK(atomic_load_i32_acq(&ctx.ran) == 1, "parked task stays parked without a signal");

	uint64_t wait_id = (uint64_t)atomic_load_i32_acq(&ctx.hold);
	assets_task_signal(wait_id);
	AST_CHECK(ast_wait(&ctx.ran, 2, 3000),                  "signal re-runs the parked action");
	AST_CHECK(ast_header(tex)->state == asset_state_loaded, "signaled task completed the asset");

	// Stale ids are expected after completion, and must no-op
	assets_task_signal(wait_id);

	tex_release(tex);
}

///////////////////////////////////////////

// dep_state_at_run doubles as "stayed off the workers" here, which with
// workers running is what main affinity has to guarantee.
static asset_action_result_ ast_action_on_main(asset_task_t*, asset_header_t* asset, void* data) {
	ast_ctx_t* ctx = (ast_ctx_t*)data;
	atomic_store_i32(&ctx->dep_state_at_run, assets_on_asset_thread() ? 0 : 1);
	asset->state = asset_state_loaded;
	atomic_increment(&ctx->ran);
	return asset_action_done;
}

static void ast_test_main_affinity() {
	tex_t tex = tex_create(tex_type_image, tex_format_rgba32);

	static const asset_action_t actions[] = { { ast_action_on_main, asset_affinity_main } };
	ast_ctx_t ctx = {};
	ctx.dep_state_at_run = -1;
	ast_add_task(tex, &ctx, actions, 1, nullptr, asset_state_none);

	AST_CHECK(ast_wait(&ctx.ran, 1, 3000),                     "main-affinity action ran");
	AST_CHECK(atomic_load_i32_acq(&ctx.dep_state_at_run) == 1, "main-affinity action stayed off the workers");

	tex_release(tex);
}

///////////////////////////////////////////

// Ends the session. Contexts live here so they outlast sk_shutdown.
static void ast_test_shutdown() {
	// A task mid-action at shutdown finishes, while a queued one that can't
	// start yet, or one parked on a wait, is abandoned through on_failure.
	tex_t in_flight = tex_create(tex_type_image, tex_format_rgba32);
	tex_t dep       = tex_create(tex_type_image, tex_format_rgba32);
	tex_t gated     = tex_create(tex_type_image, tex_format_rgba32);
	tex_t parked    = tex_create(tex_type_image, tex_format_rgba32);
	ast_header(dep)->state = asset_state_loading;

	static const asset_action_t slow_actions[] = { { ast_action_load_slow } };
	static const asset_action_t load_actions[] = { { ast_action_load } };
	static const asset_action_t park_actions[] = { { ast_action_parks } };
	ast_ctx_t in_flight_ctx = {};
	ast_ctx_t gated_ctx     = {};
	ast_ctx_t parked_ctx    = {};
	gated_ctx.dep = ast_header(dep);
	ast_add_task(in_flight, &in_flight_ctx, slow_actions, 1, nullptr, asset_state_none);
	ast_add_task(gated,     &gated_ctx,     load_actions, 1, dep,     asset_state_loaded);
	ast_add_task(parked,    &parked_ctx,    park_actions, 1, nullptr, asset_state_none);
	AST_CHECK(ast_wait(&parked_ctx.ran,         1, 3000), "parked task reached its park before shutdown");
	AST_CHECK(ast_wait(&in_flight_ctx.started, 1, 3000), "in-flight task started before shutdown");

	assets_stop_workers();

	AST_CHECK(atomic_load_i32_acq(&in_flight_ctx.ran) == 1,     "shutdown lets an in-flight task finish");
	AST_CHECK(atomic_load_i32_acq(&gated_ctx.failed)  == 1,     "shutdown routes an unstarted task through on_failure");
	AST_CHECK(atomic_load_i32_acq(&gated_ctx.ran)     == 0,     "unstarted task never runs the action");
	AST_CHECK(atomic_load_i32_acq(&gated_ctx.freed)   == 1,     "unstarted task's load data is freed");
	AST_CHECK(ast_header(gated)->refs == 1,                     "unstarted task released its asset ref");
	AST_CHECK(atomic_load_i32_acq(&parked_ctx.failed) == 1,     "shutdown routes a parked task through on_failure");
	AST_CHECK(atomic_load_i32_acq(&parked_ctx.ran)    == 1,     "parked task never re-runs its action");
	AST_CHECK(atomic_load_i32_acq(&parked_ctx.freed)  == 1,     "parked task's load data is freed");
	AST_CHECK(ast_header(parked)->refs == 1,                    "parked task released its asset ref");

	// Loads queued after the stop are refused, so the log_err below this is
	// expected output.
	tex_t     late     = tex_create(tex_type_image, tex_format_rgba32);
	ast_ctx_t late_ctx = {};
	ast_header(late)->state = asset_state_loading;
	ast_add_task(late, &late_ctx, load_actions, 1, nullptr, asset_state_none);
	AST_CHECK(late_ctx.failed == 1 && late_ctx.ran == 0,        "late task is refused through on_failure");
	AST_CHECK(late_ctx.freed  == 1,                             "late task's load data is freed");
	AST_CHECK(ast_header(late)->state == asset_state_error,     "late task's asset doesn't sit loading");
	AST_CHECK(ast_header(late)->refs  == 1,                     "late task released its asset ref");

	// Nothing services blocking jobs anymore, so a foreign thread must get
	// turned away rather than wait forever.
	ast_foreign_t job = {};
	job.tex = tex_create(tex_type_image, tex_format_rgba32);
	ast_thread_t thread = ast_foreign_start(&job);
	bool         done   = ast_wait(&job.done, 1, 10000);
	AST_CHECK(done, "blocking job from a foreign thread is refused after stop");
	if (done) ast_foreign_join(thread);

	tex_release(job.tex);
	tex_release(late);
	tex_release(in_flight);
	tex_release(dep);
	tex_release(gated);
	tex_release(parked);

	// Bindings like Rust's Drop can remove callbacks and release after
	// shutdown, which must be a harmless no-op.
	mesh_t bound = mesh_create();
	mesh_on_load(bound, ast_on_load_noop, nullptr);

	sk_shutdown();

	mesh_on_load_remove(bound, ast_on_load_noop);
	mesh_release       (bound);
}

///////////////////////////////////////////

// An asset waiting in the destroy queue can't be picked back up by
// index or id, and a raw-pointer revival that queues it twice destroys it once.
static void ast_test_queued_release() {
	assets_destroy_released();
	tex_t           tex    = tex_create(tex_type_image, tex_format_rgba32);
	asset_header_t* header = ast_header(tex);
	int32_t         index  = -1;
	for (int32_t i = 0; i < assets_count() && index == -1; i++) {
		asset_t at = assets_get_index(i);
		if (at == tex) index = i;
		if (at != nullptr) asset_release(at);
	}
	char id[64];
	snprintf(id, sizeof(id), "%s", tex_get_id(tex));
	int32_t count = assets_count();

	AST_CHECK(index >= 0,                                       "a new asset is reachable by index");
	tex_release(tex);
	AST_CHECK(assets_get_index(index) == nullptr,               "get_index refuses an asset queued for destruction");
	AST_CHECK(tex_find(id)            == nullptr,               "find refuses an asset queued for destruction");
	AST_CHECK(assets_count() == count,                          "a released asset waits for the destroy pass");

	assets_addref(header);
	tex_release(tex);
	assets_destroy_released();
	AST_CHECK(assets_count() == count - 1,                      "an asset queued twice is destroyed once");
}

///////////////////////////////////////////

namespace sk { extern array_t<asset_header_t*> assets; }

// By id, since stepping can create and free other assets at the same address.
static bool ast_registered(const char* id) {
	id_hash_t hash = hash_string(id);
	for (int32_t i = 0; i < assets.count; i++)
		if (assets[i]->id == hash) return true;
	return false;
}

static int32_t ast_loaded_calls = 0;
static void    ast_count_loaded(tex_t, void*) { ast_loaded_calls += 1; }

// The end of the frame is the only place assets are destroyed or OnLoaded
// runs, so drawing then releasing is safe, and blocking getters run neither.
static void ast_test_end_of_frame() {
	material_t material = material_find(default_id_material);
	mesh_t     mesh     = mesh_gen_cube({ 1,1,1 });
	mesh_set_id    (mesh, "ast/drawn_then_released");
	render_add_mesh(mesh, material, matrix_identity, { 1,1,1,1 }, render_layer_0);
	mesh_release   (mesh);

	tex_t loading = tex_create(tex_type_image, tex_format_rgba32);
	tex_on_load(loading, ast_count_loaded, nullptr);
	static const asset_action_t actions[] = { { ast_action_load_slow } };
	ast_ctx_t ctx = {};
	ast_add_task(loading, &ctx, actions, 1, nullptr, asset_state_none);
	tex_get_width(loading);
	AST_CHECK(ast_registered("ast/drawn_then_released"),   "a blocking getter doesn't destroy a released asset");
	AST_CHECK(ast_loaded_calls == 0,                       "a blocking getter doesn't run OnLoaded");

	sk_step(nullptr);
	AST_CHECK(!ast_registered("ast/drawn_then_released"),  "the frame's end destroys an asset released after drawing");
	AST_CHECK(ast_wait(&ast_loaded_calls, 1, 3000),        "OnLoaded runs at the frame's end");
	AST_CHECK(ast_wait(&ctx.freed,        1, 3000),        "the load task finished");

	mesh_t  held  = mesh_gen_cube({ 1,1,1 });
	model_t model = model_create_mesh(held, material);
	mesh_set_id (held,  "ast/held_by_model");
	model_set_id(model, "ast/holding_model");
	mesh_release (held);
	model_release(model);
	assets_destroy_released();
	AST_CHECK(!ast_registered("ast/holding_model") && !ast_registered("ast/held_by_model"), "a model and the mesh only it held go in one pass");

	tex_release     (loading);
	material_release(material);
}

///////////////////////////////////////////

// Every asset handle the API hands back is owned by the caller, out parameters included.
static void ast_test_returned_refs() {
	mesh_t     mesh     = mesh_gen_cube({ 1,1,1 });
	material_t material = material_find(default_id_material);
	model_t    model    = model_create_mesh(mesh, material);
	material_release(material);

	int32_t  refs_before = ((asset_header_t*)mesh)->refs;
	mesh_t   hit         = nullptr;
	ray_t    at          = {};
	bool32_t found       = model_ray_intersect_bvh_detailed(model, ray_t{ {0,0,2}, {0,0,-1} }, cull_none, &at, &hit, nullptr, nullptr);
	AST_CHECK(found && hit == mesh,                               "bvh_detailed reports the mesh it hit");
	AST_CHECK(((asset_header_t*)mesh)->refs == refs_before + 1,   "bvh_detailed's mesh out param adds a reference");
	mesh_release(hit);
	AST_CHECK(((asset_header_t*)mesh)->refs == refs_before,       "releasing the returned mesh balances it");

	model_release(model);
	mesh_release (mesh);
}

///////////////////////////////////////////

// A copy owns its node info, so releasing one leaves the other intact.
static void ast_test_model_copy_info() {
	mesh_t     mesh     = mesh_gen_cube({ 1,1,1 });
	material_t material = material_find(default_id_material);
	model_t    model    = model_create_mesh(mesh, material);
	material_release(material);
	mesh_release    (mesh);

	model_node_id root = model_node_get_root(model);
	model_node_info_set(model, root, "key", "value");
	model_t copy = model_copy(model);
	AST_CHECK(strcmp(model_node_info_get(copy, root, "key"), "value") == 0, "a model copy carries node info");

	model_node_info_set(copy, root, "key", "changed");
	model_release(copy);
	assets_destroy_released();
	const char* original = model_node_info_get(model, root, "key");
	AST_CHECK(original != nullptr && strcmp(original, "value") == 0,     "releasing a copy leaves the original's node info");
	model_release(model);
}

///////////////////////////////////////////

int asset_tests_run() {
	sk_settings_t settings = {};
	settings.app_name      = "StereoKitC Asset Tests";
	settings.mode          = app_mode_offscreen;
	settings.standby_mode  = standby_mode_none;
	if (!sk_init(settings)) {
		log_err("[asset_test] sk_init failed");
		return 1;
	}

	ast_test_auto_id_unique    ();
	ast_test_dep_satisfied     ();
	ast_test_dep_completes_later();
	ast_test_dep_errors        ();
	ast_test_dep_meta          ();
	ast_test_many_dependents   ();
	ast_test_dep_never_loading ();
	ast_test_self_dependency   ();
	ast_test_blocking_job_foreign_thread();
	ast_test_sliced_action     ();
	ast_test_wait_signal       ();
	ast_test_main_affinity     ();
	ast_test_queued_release    ();
	ast_test_end_of_frame      ();
	ast_test_returned_refs     ();
	ast_test_model_copy_info   ();
	ast_test_shutdown          ();

	if (ast_failures == 0) log_info("[asset_test] all tests passed!");
	else                   log_errf("[asset_test] %d checks failed!", ast_failures);
	return ast_failures;
}
