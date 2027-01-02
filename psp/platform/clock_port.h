/*
 * clock_port.h - Minimal link-time clock/time port for ShadowSneS.
 *
 * This header is PSP/PSPSDK-free. Adapters provide the implementations:
 * - PSP adapter: maps to sceKernelLibcGettimeofday / sceKernelDelayThread / tick.
 * - Host/test adapter: maps to POSIX clock_gettime/usleep or deterministic fakes.
 *
 * Error codes: functions return 0 on success and a negative value on failure
 * (CLOCK_PORT_ERR_*).
 *
 * Ownership: caller owns output structs. No dynamic allocation.
 */
#ifndef SHADOWSNES_PLATFORM_CLOCK_PORT_H
#define SHADOWSNES_PLATFORM_CLOCK_PORT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    CLOCK_PORT_OK = 0,
    CLOCK_PORT_ERR_UNAVAILABLE = -1,
    CLOCK_PORT_ERR_INVALID_ARG = -2
};

/*
 * Portable wall-clock time value.
 * seconds: whole seconds since an adapter-defined epoch (Unix epoch on host).
 * microseconds: fractional part in [0, 999999].
 */
typedef struct ClockPortTime {
    int64_t seconds;
    int32_t microseconds;
} ClockPortTime;

/* Returns current wall-clock time. */
int clock_port_get_time(ClockPortTime *out_time);

/* Returns a monotonic tick in microseconds (for profiling/frame pacing). */
uint64_t clock_port_ticks_us(void);

/* Sleeps for at least the requested number of microseconds. */
void clock_port_sleep_us(uint32_t microseconds);

#ifdef __cplusplus
}
#endif

#endif /* SHADOWSNES_PLATFORM_CLOCK_PORT_H */
