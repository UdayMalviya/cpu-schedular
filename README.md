# CPU Scheduling Simulator

[![CI](https://github.com/UdayMalviya/cpu-schedular/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/UdayMalviya/cpu-schedular/actions/workflows/ci.yml)

A CPU scheduling simulator written in **C23** with strict compiler warnings (`-Wall -Wextra -Werror -Wpedantic`), zero external runtime dependencies, and explicit memory ownership across modular components.

## Current Status

The core architecture, data structures, interfaces, ADRs, and CI pipeline are in place. The simulation engine implementation, scheduling algorithms, and automated test suite are next.

| Component | Files | Status |
|-----------|-------|--------|
| Process & timeline models | `include/process.h`, `include/timeline.h` | Complete |
| Circular ready queue | `include/ready_queue.h`, `src/ready_queue.c` | Complete |
| Pluggable scheduler interface | `include/scheduler.h`, `src/scheduler.c` | Complete (incl. `max_run_duration`) |
| Validated dynamic timeline buffer | `include/timeline_buffer.h`, `src/timeline_buffer.c` | Complete |
| Simulation engine | `include/simulation.h` (`src/simulation.c` planned) | Header finalized |
| Scheduling algorithms | `src/algorithms/` | Planned |
| CLI, metrics & Gantt output | `src/main.c` | Stub only |
| Unit tests & sample workloads | `tests/`, `data/` | Planned |
| CI pipeline | `.github/workflows/ci.yml` | Active |

## Key Design Highlights

- **Immutable specs vs. runtime state:** `ProcessSpec` holds static input (`pid`, `arrival_time`, `burst_time`, `priority` where lower value = higher priority); `Process` tracks mutable execution state using `int64_t` timestamps.
- **Non-owning $O(1)$ ready queue:** `ReadyQueue` is a fixed-capacity circular FIFO queue holding non-owning `Process *` pointers with overflow guards and idempotent destruction.
- **Vtable-based scheduler:** `SchedulerOps` encapsulates `init`, `destroy`, `on_process_ready`, `select_next`, `should_preempt`, and `max_run_duration` behind an opaque `void *state` pointer.
- **Validated timeline storage:** `TimelineBuffer` dynamically doubles capacity, enforces valid segment types (`TIMELINE_PROCESS`, `TIMELINE_IDLE`, `TIMELINE_CONTEXT_SWITCH`), `TIMELINE_NO_PID` (`-1`) sentinels, and non-overlapping chronological order; exposed externally via a read-only `Timeline` value view.
- **Clear simulation ownership:** `Simulation` owns the `Scheduler`, fixed-size runtime `Process` array, `TimelineBuffer`, clock, and lifecycle state (`bool initialized`), supporting empty workloads (`process_count == 0`) and direct process-to-process context-switch tracking (`last_pid`).

## Project Structure

```text
.
├── .github/workflows/
│   └── ci.yml                  # GitHub Actions CI workflow
├── data/                       # Sample workloads (planned)
├── docs/
│   ├── adr/                    # Architecture Decision Records (0001–0007)
│   └── review-fixes.md         # Code review fixes and rationale
├── include/
│   ├── process.h               # ProcessSpec, ProcessState, Process
│   ├── ready_queue.h           # Fixed-capacity circular ReadyQueue API
│   ├── scheduler.h             # SchedulerOps vtable & wrapper API
│   ├── simulation.h            # Simulation engine API & ownership contract
│   ├── timeline.h              # TimelineSegment, TIMELINE_NO_PID, Timeline view
│   └── timeline_buffer.h       # Dynamic validated TimelineBuffer API
├── src/
│   ├── algorithms/             # Scheduling algorithm implementations (planned)
│   ├── main.c                  # Entry point (currently a stub)
│   ├── ready_queue.c
│   ├── scheduler.c
│   └── timeline_buffer.c
├── tests/                      # Automated tests (planned)
├── LICENSE                     # Apache License 2.0
└── Makefile
```

## Build & Run

### Prerequisites
- **GCC 14+** (for `-std=c23`)
- **Make** and a POSIX-compatible shell (on Windows, use MSYS2, Git Bash, or WSL)

### Commands

```bash
make          # Build build/scheduler with strict C23 flags
make run      # Build and run the binary
make clean    # Remove build/scheduler
```

Compiler flags used by [Makefile](Makefile):

```text
-std=c23 -Wall -Wextra -Werror -Wpedantic -g
```

## Continuous Integration

GitHub Actions ([.github/workflows/ci.yml](.github/workflows/ci.yml)) runs on every `push` and `pull_request` to `main`:

1. Installs **GCC 14** on `ubuntu-24.04`.
2. Builds the project via `make CC=gcc-14`.
3. Syntax-checks every header in `include/*.h` standalone (`-x c -fsyntax-only`).
4. Runs a smoke check of `./build/scheduler`.

## Documentation

- [Architecture Decision Records (ADRs)](docs/adr/README.md)
  - [ADR-0001](docs/adr/0001-use-c23-with-strict-warnings.md) — Use C23 with Strict Compiler Warnings and Make
  - [ADR-0002](docs/adr/0002-separate-immutable-spec-from-runtime-process-state.md) — Separate Immutable Process Specification from Runtime State
  - [ADR-0003](docs/adr/0003-fixed-capacity-non-owning-circular-ready-queue.md) — Use a Fixed-Capacity Non-Owning Circular Ready Queue
  - [ADR-0004](docs/adr/0004-vtable-based-scheduler-interface.md) — Use a Vtable-Based Pluggable Scheduler Interface
  - [ADR-0005](docs/adr/0005-validated-timeline-buffer-and-readonly-view.md) — Use a Validated Dynamic Timeline Buffer with a Read-Only View
  - [ADR-0006](docs/adr/0006-simulation-engine-ownership-and-execution-model.md) — Simulation Engine Ownership and Event-Driven Execution Model
  - [ADR-0007](docs/adr/0007-execution-boundary-callback-for-event-driven-scheduling.md) — Add Execution-Boundary Callback for Event-Driven Scheduling
- [Code Review Fixes & Rationale](docs/review-fixes.md)

## Roadmap

- [ ] Implement `src/simulation.c` (event-driven engine, context-switch accounting, equal-timestamp ordering)
- [ ] Implement scheduling algorithms in `src/algorithms/` (e.g., FCFS, SJF, SRTF, Round Robin, Priority)
- [ ] Add unit tests in `tests/` and a `test` target in `Makefile`
- [ ] Wire `make test` and AddressSanitizer/UBSan runs into CI
- [ ] Add CLI workload loading (`data/`), Gantt chart output, and metrics calculation (waiting, turnaround, response time)

## License

This project is licensed under the [Apache License 2.0](LICENSE).
