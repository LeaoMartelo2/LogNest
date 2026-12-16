### LogNest 3.3.1

- Allow falling back to `LOGNEST_UNKNOWN_PREFIX` again instead of failing the log when passing a invalid prefix.

### LogNest 3.3.0
    
 - Removed max log file size limits and log file truncating features.
 - Unified date/time stamps fetching/formatting, preventing edge cases / desync
 - Removed forcing `_POSIX_C_SOURCE` on the translation unit
    - Improved C99->C23 compatibility
 - Reduced the damage from including windows.h when compiling to WIN32
    - Now also defines `NOMINMAX` togather with `WIN32_LEAN_AND_MEAN`
 - Added `LOGNEST_PATH_MAX`
 - Fixed some internal functions being affected by `LOGNEST_API` and some public functions not when they should.

### Lognest 3.2.6

 - Added compiletime type-checking on printf-like functions on GCC and Clang
 - Fixed a typo on `lognest__unlock` on posix implementation
 - Removed Warnings related to (old) 3.2.6-stub
    - This means it is trully inert now and will serve as a stepping stone for the planed changes without interfering with current version

<del>

### Lognest 3.2.6-stub

- Added compiletime type-checking on printf-like functions on GCC and Clang.
- Improved code related to Timestamps and Datestamps
    - (Not implemented) Unified get date and time calls to prevent certain edge cases / desync
    - (Not implemented) Improve the performance by removing call/formatting overhead when disabled

</del>

### LogNest 3.2.5

- Improve Win32 support for `LOGNEST_THREADSAFE` by removing `lognest__mutex_inited` lazy initialization
    - Now uses `SRWLOCK` on Win32, still heavily untested, feedback is appreciated.
- Made it more obvious `LOGNEST_DISABLE_*` only remove call overhead on the `LOGNEST_IMPLEMENTATION` translation unit.

### LogNest 3.2.4

- Fixed a typo in `_POSIX_C_SOURCE` define

### LogNest 3.2.3
 
- Now has support from standard C99 to C23 (including C29, or C2y stub support)

### LogNest 3.2.2

- Improved support for the `LOGNEST_MAYBE_UNUSED` functionality to suppres `LOGNEST_DISABLE_*`d functions related warnings on multiple C standards
    - Support for MSVC 
- Fixed some other internal functions not being labeled with `LOGNEST_API`

### LogNest 3.2.1

- Fixed unused function warnings when using the `LOGNEST_DISABLE_*` configuration macros
    - Uses `[[]]` attributes in C23
    - Tries to support `__attribute__` on older standards
    - Does not support MSVC's `__declspec` (For now)

### LogNest 3.2.0

- Added `lognest_init_file(FILE *stream)` to use a caller-owned FILE handle (or stdout, stderr) without taking ownership / closing on shutdown
- Added `lognest_set_level(LOGNEST_LOGTYPES min_level)` and `LN_NONE` for runtime log level filtering
- Added `lognest_set_max_size(uint64_t max_bytes)` to rotate / truncate Lognest owned files when a new entry would exceed the configured size cap
- Added opt-in `#define LOGNEST_THREADSAFE` for mutex support 
    - `CRITICAL_SECTION` on Win32
    - `pthread_mutex_t` on POSIX
- Improved support for `LOGNEST_UNKNOWN_PREFIX`
- Added a giant block comment documentating the #define configurations and initialization/runtime configuration on the library itself
- Made the `LOGNEST_DISABLE_*` macros to actually remove the call overhead instead of early return
- Switched to fixed size integers across platforms (`<stdint.h>`)
- Made `lognest_shutdown` and the new `lognest_set_level` and `lognest_set_max_size` and some other functions return bool for error/status checking
- Switched local time formatting to `localtime_r()` (POSIX) / `localtime_s()` (WIN32) for thread safety
- Ommited the year on the copyright notice
- Fixed a typo in `LOGNEST_DISABLE_ERROR`, making it actually disable error logs now
- Improved `lognest()` response against NULL format strings and mapped unknown log levels to `LOGNEST_UNKNOWN_PREFIX` instad of NULL
- Made re-initialization work more cleanly with propper state cleaning on `lognest_shutdown()`

### LogNest 3.1.0

- Reintroduced `LOGNEST_DISABLE_TIMESTAMP` and `LOGNEST_DISABLE_DATESTAMP`

### LogNest 3.0.0

- Rewrite the whole library from scratch
- This is a regression in some functionality, but strictly to non-important / easily re-implementable

- Removed: `LOGNEST_FILE` macro, `LOGNEST_DISABLE` for timestamp and datestamp, and `ALLOW_CRASH`

### LogNest 2.1.6

- Fix issue with `LOGNEST_API` macro causing some issues with its defult behaviour, now its up to the user to enable it.
- Add macro to replace force exiting / crashing on error function with your own.

### LogNest 2.1.5 

- Added `LOGNEST_API` macro (defaulted to `static inline`) to allow you to change how lognest functions are defined.

- Added macros to change the prefix of the log level identifier, add this before the implementation define:

```c 
#define LOGNEST_<TRACE/WARN/ERROR/DEBUG>_PREFIX "<custom prefix goes here>"
```

- Added split the macro to divide the timestamp do allow to individually disable the date-stamp with `#define LOGNEST_DISABLE_DATESTAMP`
- Renamed some internal macros with common names to avoid name hogging.
- Added a option to allow crashing on error:
```c
#define LOGNEST_ALLOW_CRASH
```

### LogNest 2.1 

- Renamed some internal functions to avoid name hogging.
- Added the ability to disable the `Timestamp` on logging.

use: 
```c 
#define LOGNEST_DISABLE_TIMESTAMP
```

before defining the implementation.


- Fixed some UX around changing the file being logged to.

you can now do:

```c 
#define LOGNEST_FILE "path/to/log/filename.log"
```
before defining the implementation


## LogNest 2.0 

   - Improved compiler compatibility by removing some parts of the code that i didn't knew were GNU extensions.

 - Added new Macros for disabling a log level entirely

- you can now disable any log level with:

```c
#define LOGNEST_DISABLE_TRACE
#define LOGNEST_DISABLE_WARN
#define LOGNEST_DISABLE_ERROR
#define LOGNEST_DISABLE_DEBUG
``` 

That has to be defined before the implementation define, that is already before the #include

  -  Added a new macro that returns a c literal of the current LogNest version
