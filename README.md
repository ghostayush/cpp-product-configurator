# C++ Product Configurator (CPQ-style Engine)

A rule-based product configuration engine in C++17, backed by SQLite —
modeled on the core logic behind CPQ (Configure-Price-Quote) systems like
Camos: a user selects components, and the engine validates the selection
against business rules (dependencies, exclusions, mandatory categories)
and computes a total price.

## Why this project

CPQ platforms work by letting a customer build a product from a catalog
of options while a rules engine enforces what combinations are valid.
This project re-implements that core loop from scratch in C++:

- **OOP design**: abstract `Constraint` base class with three concrete
  rule types (`RequiresConstraint`, `ExcludesConstraint`,
  `RequiredCategoryConstraint`) — a textbook Strategy pattern. Adding a
  new rule type never requires touching `ConfiguratorEngine`.
- **Relational database integration**: catalog, rules, and saved
  configurations are persisted in SQLite via a `Database` class that
  isolates all SQL behind a clean repository-style API — nothing else in
  the codebase includes `<sqlite3.h>`.
- **Layered architecture**: `Component`/`Configuration` (domain model) →
  `Constraint` (business rules) → `Database` (persistence) →
  `ConfiguratorEngine` (orchestration/facade) → `main.cpp` (CLI).

## Project structure

```
configurator/
├── CMakeLists.txt
├── include/             # headers (interfaces)
│   ├── Component.h
│   ├── Configuration.h
│   ├── Constraint.h
│   ├── Database.h
│   └── ConfiguratorEngine.h
├── src/                  # implementation
│   ├── Component.cpp
│   ├── Configuration.cpp
│   ├── Constraint.cpp
│   ├── Database.cpp
│   ├── ConfiguratorEngine.cpp
│   └── main.cpp
└── README.md
```

## Build & run

Requires CMake, a C++17 compiler, and SQLite3 dev headers.

```bash
# Ubuntu/Debian
sudo apt-get install -y libsqlite3-dev cmake g++

mkdir build && cd build
cmake ..
make
./configurator
```

On first run it creates `configurator.db` and seeds a sample catalog:
Chassis (Compact/Standard/HeavyDuty), Engine (I4/V6/V8), Cooling
(Standard/HeavyDuty), Interior (Cloth/Leather) — plus three rules:

- `Engine: V8` **requires** `Cooling: HeavyDuty`
- `Chassis: Compact` **excludes** `Engine: V8`
- `Chassis` and `Engine` selections are **mandatory**

## Example session

```
1. View catalog
2. Select a component        -> pick Chassis: Compact (1), Engine: V8 (6)
4. Validate configuration     -> INVALID:
                                  - 'Engine: V8' requires 'Cooling: HeavyDuty'
                                  - 'Chassis: Compact' and 'Engine: V8' cannot be selected together
5. Save configuration         -> persists selections to SQLite
6. Load a saved configuration -> restores a Configuration by name
```

## Extending it

- Add a new rule type: subclass `Constraint`, implement `isSatisfied()`
  and `violationMessage()`, load it in `Database::loadConstraints()`.
  No other class needs to change.
- Swap SQLite for another RDBMS: only `Database.cpp`/`Database.h` would
  need to change (e.g. to MySQL via a connector) — the rest of the
  codebase is storage-agnostic.
- Add a price-rules layer (discounts, bundle pricing) as another
  strategy class operating on `Configuration`.

## Resume bullet (for reference)

> Built a C++17 rule-based product configuration engine (CPQ-style) with
> a SQLite-backed repository layer; implemented an extensible Strategy
> pattern for business rules (dependency, exclusion, mandatory-category
> constraints) validated against user selections, with save/load
> persistence for configurations.
