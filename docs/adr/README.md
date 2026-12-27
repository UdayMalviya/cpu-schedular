# Architecture Decision Records (ADRs)

This directory documents the key architectural decisions made for the CPU Scheduling Simulator, along with the context, alternatives considered, and consequences of each decision.

## Index

| ADR | Title | Status | Date |
|-----|-------|--------|------|
| [0001](0001-use-c23-with-strict-warnings.md) | Use C23 with Strict Compiler Warnings and Make | Accepted | 2026-12-20 |
| [0002](0002-separate-immutable-spec-from-runtime-process-state.md) | Separate Immutable Process Specification from Runtime State | Accepted | 2026-12-20 |
| [0003](0003-fixed-capacity-non-owning-circular-ready-queue.md) | Use a Fixed-Capacity Non-Owning Circular Ready Queue | Accepted | 2026-12-20 |
| [0004](0004-vtable-based-scheduler-interface.md) | Use a Vtable-Based Pluggable Scheduler Interface | Accepted | 2026-12-27 |

## Adding a New ADR

1. Create a new file named `NNNN-short-kebab-case-title.md` using the next sequential number.
2. Include the sections: **Status**, **Date**, **Context**, **Decision**, **Alternatives Considered**, and **Consequences**.
3. Update the index table above.

Common statuses: `Proposed`, `Accepted`, `Deprecated`, `Superseded by ADR-NNNN`.
