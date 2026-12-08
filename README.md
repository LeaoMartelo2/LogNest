# LogNest

A simple, customizable single-header logging library for C.

![image](images/example2.png)
<sub>Default output configuration</sub>

## Instalation

Just grab the `lognest.h` file.

```sh
wget https://raw.githubusercontent.com/LeaoMartelo2/LogNest/main/lognest.h
```

## Quick Start

Define `LOGNEST_IMPLEMENTATION` in **one** source file before including `lognest.h`

Other files can simple `#include "lognest.h>"` to serve as header

![](images/usage2.png)

### Thread Safety & Linkage
- `#define LOGNEST_THREADSAFE` 
    - Enables mutex locking (`CRITICAL_SECTION` on Windows, `pthread_mutex_t` on POSIX).

- `#define LOGNEST_API` 
    - Overrides function linkage/visibility (for example, `static inline` in a single `.c` file

- `LOGNEST_DISABLE_TRACE`, `LOGNEST_DISABLE_WARN`, `LOGNEST_DISABLE_ERROR`, `LOGNEST_DISABLE_DEBUG` 
    - Strips disabled `lognest_*` macro calls at compile time, avoiding call overhead and argument evaluation.

- `LOGNEST_TRACE_PREFIX`, `LOGNEST_WARN_PREFIX`, `LOGNEST_ERROR_PREFIX`, `LOGNEST_DEBUG_PREFIX`, `LOGNEST_UNKNOWN_PREFIX` 
    - Customizes level prefixes (include brackets or separators if you want them).


- `LOGNEST_DISABLE_TIMESTAMP`
    - Omits `[HH:MM:SS]`.
- `LOGNEST_DISABLE_DATESTAMP` 
    - Omits `[yy/mm/dd]`.
