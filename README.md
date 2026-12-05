# FunctionDB

This documentation was created with AI assistance.

FunctionDB is an experimental C++ project for storing data points and searching
them with user-defined similarity functions.

## Similarity model

Similarity is expressed through one or more **residual functions**. Each
residual evaluates a data point against a relationship or condition of
interest. A residual value of `0` means that the point satisfies that part of
the relationship exactly; non-zero values describe its deviation. For example,
the residual `y - x` is zero for points that lie on the line `y = x`.

FunctionDB processes residuals in three steps:

1. An error metric transforms each residual. `ABSOLUTE` uses its magnitude
   (`|r|`), `SQUARED` uses `r * r`, and `NONE` leaves it unchanged.
2. An aggregation combines the transformed residuals, for example by sum, mean,
   or maximum. The default aggregation is `SUM`.
3. A score mapping optionally transforms the aggregate. The default `NONE`
   returns it unchanged; `INVERSEONEPLUS` maps it to `1 / (1 + error)`, where a
   zero error produces a score of `1`.

The default error metric is `NONE`, the default aggregation is `SUM`, and the
default score mapping is `NONE`.

This lets a query describe similarity in terms of the relationships that matter
for its data, rather than relying only on a fixed distance metric. The project
also provides built-in functions such as `zeroMAE` and `identityMAE`.

See the [query language reference](docs/query-language.md) for token
descriptions, syntax, and examples.

## Requirements

- CMake 3.25 or newer
- A C++20 compiler
- Ninja
- vcpkg

Set `VCPKG_ROOT` to the local vcpkg installation before configuring:

```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
```

GoogleTest is included in the vcpkg manifest for building the test suite.

## Configure and build

```powershell
cmake --preset default
cmake --build --preset default
```

## Run tests

```powershell
cmake --preset tests
cmake --build --preset tests
ctest --preset tests
```

## File persistence

Save a database to a JSON file and load it later with `FileHandler`:

```cpp
#include "FileHandler.h"

FunctionDB database(2);
database.insert({1.0, 2.0});

FileHandler::save(database, "points.json");
FunctionDB loaded = FileHandler::load("points.json");
```

See the [file persistence guide](docs/file-persistence.md) for the console
commands.

