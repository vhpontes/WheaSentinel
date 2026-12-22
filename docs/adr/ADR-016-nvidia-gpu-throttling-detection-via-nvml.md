# ADR-016: NVIDIA GPU Thermal Throttling Detection via NVML

- **Status:** Proposed (implemented on a draft branch, not yet validated on hardware)
- **Context:** The throttling marker (`HIST_EV_THROTTLE`, ADR-011) has been driven by Intel PROCHOT since v2.1.0, but a GPU that downclocks from heat was invisible in the charts and the event log. AMD Ryzen CPUs expose no documented, validated register for the same signal, and no AMD hardware was available to test an undocumented SMU read.
- **Decision:**
  1. `ReadGpuThrottle()` (called each tick) reads the NVML clock throttle reasons of the monitored NVIDIA device. The function is resolved at run time (`nvmlDeviceGetCurrentClocksEventReasons`, falling back to `nvmlDeviceGetCurrentClocksThrottleReasons`) and is optional: when missing, nothing is reported.
  2. Thermal means HW slowdown (`0x08`), SW thermal slowdown (`0x20`) or HW thermal slowdown (`0x40`). Power brake (`0x80`), power caps and idle are not counted.
  3. A separate history bit `HIST_EV_GPU_THROTTLE = 0x08` keeps CPU and GPU events distinguishable in the CSV `Events` column and in the expanded chart hover (new `evGpuThrottle` string, EN / PT-BR). Markers keep the orange colour.
  4. Start / end edges are written to the daily event log as `THROTTLE` entries (WARN / INFO with duration), like Intel PROCHOT.
- **Alternatives considered:** reading AMD SMU registers for a PROCHOT or thermal-limit flag (undocumented, would be guesswork without hardware); inferring throttling from a frequency drop with the PDH `Processor Performance` counters (cannot tell thermal from power or OS policy, so it would raise false markers); reusing bit `4` for the GPU (CPU and GPU causes would be indistinguishable).
- **Consequences:** AMD Ryzen CPUs and AMD GPUs remain without a throttling marker. HW slowdown (`0x08`) can also come from a power brake on some boards, so a marker means "the GPU was forced to slow down by hardware or heat", not strictly a temperature cause. Old history files stay compatible (bit `8` is simply absent).
