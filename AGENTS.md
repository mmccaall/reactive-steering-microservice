# Agent

## An agent needs to know:

Architecture – Target hardware, core peripherals, and memory map

Build System – Toolchain, linker script, and dependency flow

Directory Purpose – What contents do src/, drivers/, tests/, config/ contain

Coding Standards – Naming conventions, static analysis rules

Interface Boundaries – HAL vs. application layers, public headers, and module APIs

Configuration Management – How pins, clocks, and feature flags are controlled

Testing Strategy – Unit test framework, hardware-in-loop setup, and simulation targets

Version Control Flow – Branching model and commit message format

# Git

## Expected structure and content of the commit messages that we agreed upon:

`git commit -m "#1 [COMMIT MESSAGE]"`

where:

`#1` – number of the issue/feature (linked to GitLab issues)

`[COMMIT MESSAGE]` – explanation of the changes and additions of the commit

Commit messages use the imperative mood (e.g., "Add feature", not "Added feature”). Subject lines limited to ~50 characters.