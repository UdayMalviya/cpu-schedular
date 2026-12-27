# ADR-0001: Use C23 with Strict Compiler Warnings and Make

- **Status:** Accepted
- **Date:** 2026-12-20

## Context

The CPU Scheduling Simulator is an MCA coursework project intended to model operating system scheduling concepts close to the hardware and without runtime overhead or heavy framework dependencies. We needed a language standard, compiler policy, build tool, and repository layout that enforce correctness early while remaining easy to build and inspect.

## Decision

- Implement the project in **C** targeting the **C23 standard** (`-std=c23`) with **GCC**.
- Enable strict compiler diagnostics in [`Makefile`](../../Makefile):
  `-Wall -Wextra -Werror -Wpedantic -g`.
- Use **Make** with automatic source discovery (`$(wildcard src/*.c src/algorithms/*.c)`), separating public headers (`include/`), core sources (`src/`), algorithm implementations (`src/algorithms/`), test inputs (`data/`), tests (`tests/`), and compiled artifacts (`build/scheduler`).

## Alternatives Considered

- **C99 / C11:** Wider compiler support on older toolchains, but misses modern C23 ergonomics and standard features.
- **C++ / Rust / Python:** Higher-level abstractions make development faster, but C better aligns with traditional OS scheduling coursework and forces explicit memory, ownership, and interface design.
- **CMake:** Better cross-platform support (including native Windows shells), but adds unnecessary configuration complexity for a small C codebase.

## Consequences

### Positive
- Warnings are promoted to errors (`-Werror`), catching type mismatches, unused variables, and non-portable constructs immediately.
- Zero external runtime dependencies; fast, simple compilation into a single binary.
- Clear separation between headers, core engine code, and per-algorithm implementations.

### Negative / Trade-offs
- Requires a GCC version with C23 support (`-std=c23`).
- `Makefile` currently uses POSIX shell commands (`mkdir -p`, `rm -f`), so Windows builds require a POSIX-compatible environment (e.g., Git Bash, MSYS2, or WSL) unless updated later.
