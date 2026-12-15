#define LOGNEST_IMPLEMENTATION
#define LOGNEST_THREADSAFE
#include "../lognest.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

static char *read_entire_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }

    long sz = ftell(f);
    if (sz < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);

    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }

    size_t read_n = fread(buf, 1, (size_t)sz, f);
    buf[read_n] = '\0';
    fclose(f);
    return buf;
}

static void test_file_init_and_reinit(void) {
    const char *path = "test_win_basic.log";
    remove(path);

    /* double shutdown before init should fail */
    assert(lognest_shutdown() == false);

    /* init with filename and write logs */
    assert(lognest_init(path) == true);
    /* duplicate init while active should fail */
    assert(lognest_init("other.log") == false);
    assert(lognest_init_file(stderr) == false);

    assert(lognest_trace("trace message %d", 1) == true);
    assert(lognest_warn("warn message") == true);
    assert(lognest_error("error message") == true);
    assert(lognest_debug("debug message") == true);

    assert(lognest_shutdown() == true);

    char *content = read_entire_file(path);
    assert(content != NULL);
    assert(strstr(content, "[LOG]  : trace message 1") != NULL);
    assert(strstr(content, "[WARN] : warn message") != NULL);
    assert(strstr(content, "[ERROR]: error message") != NULL);
    assert(strstr(content, "[DEBUG]: debug message") != NULL);
    free(content);

    /* re-initialization after shutdown should work */
    assert(lognest_init(path) == true);
    assert(lognest_trace("second session") == true);
    assert(lognest_shutdown() == true);

    content = read_entire_file(path);
    assert(content != NULL);
    assert(strstr(content, "second session") != NULL);
    free(content);

    remove(path);
    printf("[ok] test_file_init_and_reinit\n");
}

static void test_stream_init_does_not_close_caller_handle(void) {
    const char *path = "test_win_stream.log";
    remove(path);

    FILE *fp = fopen(path, "w+");
    assert(fp != NULL);

    /* null stream should fail */
    assert(lognest_init_file(NULL) == false);

    assert(lognest_init_file(fp) == true);
    assert(lognest_warn("written to external FILE*") == true);

    /* lognest_shutdown must not close fp */
    assert(lognest_shutdown() == true);

    /* fp should still be valid and writable by caller */
    assert(fputs("caller still owns stream\n", fp) != EOF);
    assert(fflush(fp) == 0);
    fclose(fp);

    char *content = read_entire_file(path);
    assert(content != NULL);
    assert(strstr(content, "written to external FILE*") != NULL);
    assert(strstr(content, "caller still owns stream") != NULL);
    free(content);

    remove(path);
    printf("[ok] test_stream_init_does_not_close_caller_handle\n");
}

static void test_runtime_log_levels(void) {
    const char *path = "test_win_levels.log";
    remove(path);

    assert(lognest_init(path) == true);

    /* filter out trace and warn */
    assert(lognest_set_level(LN_ERROR) == true);
    assert(lognest_trace("should be filtered") == false);
    assert(lognest_warn("should be filtered") == false);
    assert(lognest_error("should appear") == true);

    /* ln_none suppresses all logs */
    assert(lognest_set_level(LN_NONE) == true);
    assert(lognest_error("suppressed by LN_NONE") == false);

    /* invalid level values should return false */
    assert(lognest_set_level((LOGNEST_LOGTYPES)-1) == false);
    assert(lognest_set_level((LOGNEST_LOGTYPES)(LN_NONE + 1)) == false);

    assert(lognest_shutdown() == true);

    char *content = read_entire_file(path);
    assert(content != NULL);
    assert(strstr(content, "should be filtered") == NULL);
    assert(strstr(content, "should appear") != NULL);
    assert(strstr(content, "suppressed by LN_NONE") == NULL);
    free(content);

    remove(path);
    printf("[ok] test_runtime_log_levels\n");
}

static void test_max_size_rotation(void) {
    const char *path = "test_win_rotate.log";
    remove(path);

    assert(lognest_init(path) == true);
    /* small cap so multiple lines force truncation/rotation */
    assert(lognest_set_max_size(80) == true);

    assert(lognest_trace("first line padding text") == true);
    assert(lognest_trace("second line padding text") == true);
    assert(lognest_trace("third line after rotation") == true);

    assert(lognest_shutdown() == true);

    char *content = read_entire_file(path);
    assert(content != NULL);
    /* earlier lines should have been truncated away when cap was exceeded */
    assert(strstr(content, "third line after rotation") != NULL);
    assert(strstr(content, "first line padding text") == NULL);
    free(content);

    remove(path);
    printf("[ok] test_max_size_rotation\n");
}

static void test_null_format_and_unknown_level(void) {
    const char *path = "test_win_edge.log";
    remove(path);

    assert(lognest_init(path) == true);
    assert(lognest(LN_TRACE, NULL) == false);
    assert(lognest((LOGNEST_LOGTYPES)999, "unknown level test") == true);
    assert(lognest_shutdown() == true);

    char *content = read_entire_file(path);
    assert(content != NULL);
    assert(strstr(content, "[UNKNOWN]: unknown level test") != NULL);
    free(content);

    remove(path);
    printf("[ok] test_null_format_and_unknown_level\n");
}

#if defined(_WIN32)
#define THREAD_COUNT 4
#define LOGS_PER_THREAD 25

typedef struct {
    int thread_id;
    int failures;
} win_thread_arg_t;

static DWORD WINAPI win_thread_worker(LPVOID param) {
    win_thread_arg_t *targ = (win_thread_arg_t *)param;
    for (int i = 0; i < LOGS_PER_THREAD; i++) {
        bool ok = lognest_warn("win thread %d msg %d", targ->thread_id, i);
        if (!ok) {
            targ->failures++;
        }
    }
    return 0;
}
#endif

static void test_multithreading(void) {
#if !defined(_WIN32)
    printf("[skip] test_multithreading (non-windows)\n");
#else
    const char *path = "test_win_mt.log";
    remove(path);

    assert(lognest_init(path) == true);

    HANDLE threads[THREAD_COUNT];
    win_thread_arg_t args[THREAD_COUNT];

    for (int t = 0; t < THREAD_COUNT; t++) {
        args[t].thread_id = t;
        args[t].failures = 0;
        threads[t] = CreateThread(NULL, 0, win_thread_worker, &args[t], 0, NULL);
        assert(threads[t] != NULL);
    }

    DWORD wait_res = WaitForMultipleObjects(THREAD_COUNT, threads, TRUE, INFINITE);
    assert(wait_res == WAIT_OBJECT_0);

    for (int t = 0; t < THREAD_COUNT; t++) {
        assert(args[t].failures == 0);
        CloseHandle(threads[t]);
    }

    assert(lognest_shutdown() == true);

    char *content = read_entire_file(path);
    assert(content != NULL);

    /* count written lines to confirm none were lost or corrupted */
    int line_count = 0;
    for (char *p = content; *p != '\0'; p++) {
        if (*p == '\n') line_count++;
    }
    assert(line_count == THREAD_COUNT * LOGS_PER_THREAD);

    free(content);
    remove(path);
    printf("[ok] test_multithreading (win32 SRWLOCK)\n");
#endif
}

int main(void) {
    test_file_init_and_reinit();
    test_stream_init_does_not_close_caller_handle();
    test_runtime_log_levels();
    test_max_size_rotation();
    test_null_format_and_unknown_level();
    test_multithreading();

    printf("[confirmed] all windows lognest tests passed!\n");
    return 0;
}
