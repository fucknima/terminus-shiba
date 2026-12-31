// pump_kernel.h - kernel-side helpers for the Terminus Shiba pump path.
// Derived from jinsb Kernel.h/Kernel.m (GPL-3.0, 34306) and adapted to the
// existing KRW session lifecycle in demo_run.m.
#import <Foundation/Foundation.h>
#import "krw.h"

// Runs `hook` (inject_bootstrap) while the existing KRW session is open:
// kpf process layout, sandbox extensions for /private/var + /, a bulk read
// session, find this app's proc/task, then hook(). Ends the bulk session and
// returns 0 when hook() returned 0.  Does not call krw_init/krw_deinit.
int RCDuoPumpSessionRun(int (*hook)(void), krw_log_block_t _Nullable logger);
void RCDuoPumpSetLogger(krw_log_block_t _Nullable logger);

int fc_kread(uint64_t address, void *out, uint32_t size);       // 0 = read
int fc_kernel_39bit(void);                                      // 1 = 39-bit kernel addresses, 0 = 47-bit
uint64_t fc_strip(uint64_t pointer);                            // removes a pointer signature
uint64_t fc_proc(void);                                         // this process' proc
uint64_t fc_task(void);                                         // this process' task

// One aligned 64-bit store, read back afterwards (monotonic raise / zero /
// zero-new semantics; see jinsb Kernel.m).
int fc_kwrite64(const char *what, uint64_t address, uint64_t value, int live);
