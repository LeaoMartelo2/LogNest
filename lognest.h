/*
Copyright Henryk S. Holtman - LeaoMartelo (github.com/LeaoMartelo2)

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS “AS IS” AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/*
===============================================================================
LOGNEST CONFIGURATION MACROS
===============================================================================

Define these #define macros BEFORE #include "lognest.h" (or before defining
LOGNEST_IMPLEMENTATION) to customize build behavior, output prefixes, log
stripping, and thread safety:

1. IMPLEMENTATION AND EXPORT
    - LOGNEST_IMPLEMENTATION
        Must be defined in ONE translation unit before #include "lognest.h"
        to compile the function and state definitions. Otherwise, serves as a
        regular header.

    - LOGNEST_API
        Controls function linkage/visibility on public API functions.
        Default: empty (standard linkage).
        Examples:
            #define LOGNEST_API static inline
            #define LOGNEST_API __declspec(dllexport)
            #define LOGNEST_API __attribute__((visibility("default")))

2. THREAD SAFETY
    - LOGNEST_THREADSAFE
        Enables mutex locking so multiple threads do not interleave messages
        or race on global logger state.
        Uses SRWLOCK on _WIN32 and pthread_mutex_t on POSIX systems.
        Default: disabled.

3. LEVEL PREFIX STRINGS
    Customize the text prefix printed for each log severity level:
    - LOGNEST_TRACE_PREFIX    (default: "[LOG]  ")
    - LOGNEST_WARN_PREFIX     (default: "[WARN] ")
    - LOGNEST_ERROR_PREFIX    (default: "[ERROR]")
    - LOGNEST_DEBUG_PREFIX    (default: "[DEBUG]")
    - LOGNEST_UNKNOWN_PREFIX  (default: "[UNKNOWN]")
        Examples:
            #define LOGNEST_ERROR_PREFIX "(my custom error prefix)"

4. COMPILE-TIME LOG LEVEL STRIPPING
    ONLY STRIPS CALL OVERHEAD AND ARGUMENT EVALUATION ON THE TRANSLATION UNIT WHERE LOGNEST_IMPLEMENTATION IS DEFINED, other files, where the macro is not defined, will still have the call overhead and argument evaluation (Ex: ++i) on a early return, add -DLOGNEST_DISABLE_* to compile flags to remove call overhead globably.
    - LOGNEST_DISABLE_TRACE   (strips lognest_trace)
    - LOGNEST_DISABLE_WARN    (strips lognest_warn)
    - LOGNEST_DISABLE_ERROR   (strips lognest_error)
    - LOGNEST_DISABLE_DEBUG   (strips lognest_debug)

5. TIMESTAMP & DATESTAMP TOGGLES
    - LOGNEST_DISABLE_TIMESTAMP
        Omits the [HH:MM:SS] time tag from each log line.

    - LOGNEST_DISABLE_DATESTAMP
        Omits the [yy/mm/dd] date tag from each log line.

6. INITIALIZATION MODES, RUNTIME CONTROLS & LOG FILE SIZE CAP
    - lognest_init(const char *filename)
        Opens or creates a log file on disk in append mode (defaults to
        "latest.log" if filename is omitted/NULL). LogNest owns this FILE
        handle and closes it on lognest_shutdown().
    - lognest_init_file(FILE *stream)
        Writes to an already-open caller-managed FILE handle (such as stdout,
        stderr, or an existing file stream). LogNest does NOT take ownership
        and will not close the stream on lognest_shutdown().
    - lognest_set_level(LOGNEST_LOGTYPES min_level)
        Changes the runtime minimum log level filter (LN_TRACE, LN_WARN,
        LN_ERROR, LN_DEBUG, or LN_NONE to suppress all logs).
    - lognest_set_max_size(uint64_t max_bytes)
        Sets a byte cap for file-owned logs (0 = unlimited, the default).
        Before writing a log entry, LogNest checks current file size plus the
        estimated new line length; if it exceeds max_bytes, the file is
        truncated/rotated back to 0 bytes before writing. Only applies to files
        opened via lognest_init() (not stdout, stderr, or external FILE *).

===============================================================================
*/

#ifndef LOGNEST_H_
#define LOGNEST_H_

#define LOGNEST_VERSION_MAJOR 3
#define LOGNEST_VERSION_MINOR 2
#define LOGNEST_VERSION_PATCH 5

#define LOGNEST__STUB_VERSION_PATCH 6

#ifndef _POSIX_C_SOURCE
    #define _POSIX_C_SOURCE 200112L
#endif

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


#ifndef LOGNEST_MAYBE_UNUSED
    #if defined(__STDC_VERSION__) && __STDC_VERSION__ > 201710L
    /* we're in C23 */
        #if defined(__has_c_attribute)
            #if __has_c_attribute(maybe_unused)
                #define LOGNEST_MAYBE_UNUSED [[maybe_unused]]
            #endif 
        #endif 
    #endif

    /* fallback for older standard */
    #ifndef LOGNEST_MAYBE_UNUSED
        #if defined(__GNUC__) || defined(__clang__)
            #define LOGNEST_MAYBE_UNUSED __attribute__((unused))
        #elif defined(_MSC_VER)
            /* silences "unreferenced local function has been removed" warning on MSVC */
            #define LOGNEST_MAYBE_UNUSED __pragma(warning(suppress: 4505))
        #else 
            /* fallback of the fallback in case it all explodes on itself */
            #define LOGNEST_MAYBE_UNUSED
        #endif
    #endif
#endif



#ifndef LOGNEST_PRINTF
    #if defined(__GNUC__) || defined(__clang__)
	#define LOGNEST_PRINTF(fmt_idx, arg_idx) __attribute((format(printf, fmt_idx, arg_idx)))
    #else
	#define LOGNEST_PRINTF(fmt_idx, arg_idx)
    #endif
#endif


#ifndef LOGNEST_TRACE_PREFIX
    #define LOGNEST_TRACE_PREFIX "[LOG]  "
#endif

#ifndef LOGNEST_WARN_PREFIX
    #define LOGNEST_WARN_PREFIX  "[WARN] "
#endif

#ifndef LOGNEST_ERROR_PREFIX
    #define LOGNEST_ERROR_PREFIX "[ERROR]"
#endif

#ifndef LOGNEST_DEBUG_PREFIX
    #define LOGNEST_DEBUG_PREFIX "[DEBUG]"
#endif

#ifndef LOGNEST_UNKNOWN_PREFIX
    #define LOGNEST_UNKNOWN_PREFIX "[UNKNOWN]"
#endif

#ifndef LOGNEST_API
    #define LOGNEST_API
#endif


typedef enum {
    LN_TRACE = 0,
    LN_WARN,
    LN_ERROR,
    LN_DEBUG,
    LN_NONE
} LOGNEST_LOGTYPES;


LOGNEST_API bool lognest_init(const char *filename);
LOGNEST_API bool lognest_init_file(FILE *stream);
LOGNEST_API bool lognest_shutdown(void);

LOGNEST_API bool lognest_set_level(LOGNEST_LOGTYPES min_level);
LOGNEST_API bool lognest_set_max_size(uint64_t max_bytes);

LOGNEST_API bool lognest(LOGNEST_LOGTYPES level, const char *fmt, ...) LOGNEST_PRINTF(2, 3);

#ifdef LOGNEST_DISABLE_TRACE
    #define lognest_trace(...) ((void)0)
#else
    #define lognest_trace(...) lognest(LN_TRACE, __VA_ARGS__)
#endif

#ifdef LOGNEST_DISABLE_WARN
    #define lognest_warn(...) ((void)0)
#else
    #define lognest_warn(...) lognest(LN_WARN, __VA_ARGS__)
#endif

#ifdef LOGNEST_DISABLE_ERROR
    #define lognest_error(...) ((void)0)
#else
    #define lognest_error(...) lognest(LN_ERROR, __VA_ARGS__)
#endif

#ifdef LOGNEST_DISABLE_DEBUG
    #define lognest_debug(...) ((void)0)
#else
    #define lognest_debug(...) lognest(LN_DEBUG, __VA_ARGS__)
#endif

#ifdef __cplusplus
}
#endif

#endif /* LOGNEST_H_ */

#ifdef LOGNEST_IMPLEMENTATION

#ifdef LOGNEST_THREADSAFE
    #ifdef _WIN32
	#ifndef WIN32_LEAN_AND_MEAN
	    #define WIN32_LEAN_AND_MEAN
	#endif
    #include <windows.h>
    static SRWLOCK lognest__mutex = SRWLOCK_INIT;
    static void lognest__lock(void) { AcquireSRWLockExclusive(&lognest__mutex); }
    static void lognest__unlock(void) { ReleaseSRWLockExclusive(&lognest__mutex); }
    #else 
	#include <pthread.h>
	static pthread_mutex_t lognest__mutex = PTHREAD_MUTEX_INITIALIZER;
	static void lognest__lock(void) { pthread_mutex_lock(&lognest__mutex); }
	static void lognest__unlock(void) { pthread_mutex_unlock(&lognest__mutex); }
    #endif
#else
	static void lognest__lock(void) { return; }
	static void lognest__unlock(void) { return; }
#endif /* LOGNEST_THREADSAFE */

#ifndef LOGNEST_DISABLE_DATESTAMP
    #define LOGNEST__DATE_FMT "[%y/%m/%d]"
#else
    #define LOGNEST__DATE_FMT ""
#endif

#ifndef LOGNEST_DISABLE_TIMESTAMP
    #define LOGNEST__TIME_FMT "[%H:%M:%S]"
#else
    #define LOGNEST__TIME_FMT ""
#endif

#if defined(LOGNEST_DISABLE_DATESTAMP) && defined(LOGNEST_DISABLE_TIMESTAMP)
    #define LOGNEST__HAS_STAMP 0
#else
    #define LOGNEST__HAS_STAMP 1
#endif
    
#define LOGNEST__STAMP_FMT LOGNEST__DATE_FMT LOGNEST__TIME_FMT


static FILE *lognest__file = NULL;
static char *lognest__filename = NULL;
static bool lognest__owns_file = false;
static LOGNEST_LOGTYPES lognest__min_level = LN_TRACE;
static uint64_t lognest__max_size = 0;

#if LOGNEST__HAS_STAMP
LOGNEST_MAYBE_UNUSED
static char lognest__stamp_buf[32] = {0};
LOGNEST_MAYBE_UNUSED
static time_t lognest__stamp_time = 0;
LOGNEST_MAYBE_UNUSED
static bool lognest__stamp_ok = false;
#endif /* LOGNEST__HAS_STAMP */

static char *lognest__strdup(const char *src) {
    if (!src) return NULL;
    uint32_t len = (uint32_t)strlen(src) + 1;
    char *copy = (char *)malloc(len);
    if (copy) {
        memcpy(copy, src, len);
    }
    return copy;
}

static void lognest__reset_state(void) {
    free(lognest__filename);
    lognest__filename = NULL;
    lognest__file = NULL;
    lognest__owns_file = false;
    lognest__min_level = LN_TRACE;
    lognest__max_size = 0;
}

LOGNEST_API bool lognest_init(const char *filename) {
    lognest__lock();

    if (lognest__file != NULL) {
        lognest__unlock();
        return false;
    }

    const char *target = filename ? filename : "latest.log";
    lognest__file = fopen(target, "a");

    if (lognest__file == NULL) {
        fprintf(stderr, "[LogNest]: failed to open logfile.\n");
        lognest__unlock();
        return false;
    }

    lognest__filename = lognest__strdup(target);
    lognest__owns_file = true;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_init_file(FILE *stream) {
    lognest__lock();

    if (lognest__file != NULL) {
        lognest__unlock();
        return false;
    }

    if (stream == NULL) {
        fprintf(stderr, "[LogNest]: invalid file stream.\n");
        lognest__unlock();
        return false;
    }

    lognest__file = stream;
    lognest__filename = NULL;
    lognest__owns_file = false;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_shutdown(void) {
    lognest__lock();

    if (lognest__file == NULL) {
        lognest__unlock();
        return false;
    }

    bool ok = true;
    if (lognest__owns_file) {
        if (fflush(lognest__file) != 0) ok = false;
        if (fclose(lognest__file) != 0) ok = false;
    }

    lognest__reset_state();
    lognest__unlock();
    return ok;
}

LOGNEST_API bool lognest_set_level(LOGNEST_LOGTYPES min_level) {
    if (min_level < LN_TRACE || min_level > LN_NONE) {
        return false;
    }

    lognest__lock();
    lognest__min_level = min_level;
    lognest__unlock();
    return true;
}

LOGNEST_API bool lognest_set_max_size(uint64_t max_bytes) {
    lognest__lock();
    lognest__max_size = max_bytes;
    lognest__unlock();
    return true;
}

static struct tm *lognest__localtime_safe(const time_t *now, struct tm *out_tm) {
    if (!now || !out_tm) return NULL;
#if defined(_WIN32)
    return (localtime_s(out_tm, now) == 0) ? out_tm : NULL;
#else
    return localtime_r(now, out_tm);
#endif
}

LOGNEST_MAYBE_UNUSED 
LOGNEST_API void lognest__get_timestamp(char *buffer, uint32_t len) {
    if (buffer == NULL || len < 12) return;

    time_t now = time(NULL);
    struct tm tm_buf;
    struct tm *t = lognest__localtime_safe(&now, &tm_buf);

    if (t) strftime(buffer, len, "[%H:%M:%S]", t);
}

LOGNEST_MAYBE_UNUSED 
LOGNEST_API void lognest__get_datestamp(char *buffer, uint32_t len) {
    if (buffer == NULL || len < 12) return;

    time_t now = time(NULL);
    struct tm tm_buf;
    struct tm *t = lognest__localtime_safe(&now, &tm_buf);

    if (t) strftime(buffer, len, "[%y/%m/%d]", t);
}

LOGNEST_MAYBE_UNUSED 
LOGNEST_API bool lognest__rotate_if_needed(uint64_t incoming_bytes) {
    if (!lognest__owns_file || !lognest__file || !lognest__filename || lognest__max_size == 0) {
        return true;
    }

    long cur_pos = ftell(lognest__file);
    if (cur_pos < 0) return false;

    uint64_t current_size = (uint64_t)cur_pos;
    if (current_size + incoming_bytes <= lognest__max_size) {
        return true;
    }

    fflush(lognest__file);
    fclose(lognest__file);
    lognest__file = fopen(lognest__filename, "w");
    if (lognest__file == NULL) {
        lognest__file = fopen(lognest__filename, "a");
        if (lognest__file == NULL) {
            fprintf(stderr, "[LogNest]: failed to rotate logfile.\n");
            lognest__owns_file = false;
            return false;
        }
    }

    return true;
}

LOGNEST_API bool lognest__to_file(const char *level, const char *fmt, va_list args) {
    FILE *out = lognest__file ? lognest__file : stdout;

    char timestamp[32] = {0};
    char datestamp[32] = {0};

#ifndef LOGNEST_DISABLE_TIMESTAMP
    lognest__get_timestamp(timestamp, (uint32_t)sizeof(timestamp));
#endif /* LOGNEST_DISABLE_TIMESTAMP */

#ifndef LOGNEST_DISABLE_DATESTAMP
    lognest__get_datestamp(datestamp, (uint32_t)sizeof(datestamp));
#endif /* LOGNEST_DISABLE_DATESTAMP */

    va_list args_copy;
    va_copy(args_copy, args);
    int msg_len = vsnprintf(NULL, 0, fmt, args_copy);
    va_end(args_copy);

    if (msg_len < 0) return false;

    uint64_t approx_bytes = (uint64_t)strlen(datestamp) +
                            (uint64_t)strlen(timestamp) +
                            (uint64_t)strlen(level) +
                            3ULL +
                            (uint64_t)msg_len;

    if (!lognest__rotate_if_needed(approx_bytes)) {
        return false;
    }

    out = lognest__file ? lognest__file : stdout;

    if (fprintf(out, "%s%s%s: ", datestamp, timestamp, level) < 0) return false;
    if (vfprintf(out, fmt, args) < 0) return false;
    if (fprintf(out, "\n") < 0) return false;

    if (lognest__file && fflush(lognest__file) != 0) return false;
    return true;
}

LOGNEST_API const char *lognest__level_to_cstr(LOGNEST_LOGTYPES level) {
    switch (level) {
        case LN_TRACE:
            return LOGNEST_TRACE_PREFIX;
        case LN_WARN:
            return LOGNEST_WARN_PREFIX;
        case LN_ERROR:
            return LOGNEST_ERROR_PREFIX;
        case LN_DEBUG:
            return LOGNEST_DEBUG_PREFIX;
        default:
            return LOGNEST_UNKNOWN_PREFIX;
    }
}

LOGNEST_API bool lognest(LOGNEST_LOGTYPES level, const char *fmt, ...) {
    if (fmt == NULL) return false;

#ifdef LOGNEST_DISABLE_TRACE
    if (level == LN_TRACE) return false;
#endif

#ifdef LOGNEST_DISABLE_WARN
    if (level == LN_WARN) return false;
#endif

#ifdef LOGNEST_DISABLE_ERROR
    if (level == LN_ERROR) return false;
#endif

#ifdef LOGNEST_DISABLE_DEBUG
    if (level == LN_DEBUG) return false;
#endif

    lognest__lock();

    if (level < lognest__min_level || lognest__min_level == LN_NONE) {
        lognest__unlock();
        return false;
    }

    va_list args;
    va_start(args, fmt);
    bool written = lognest__to_file(lognest__level_to_cstr(level), fmt, args);
    va_end(args);

    lognest__unlock();
    return written;
}

#endif /* LOGNEST_IMPLEMENTATION */
