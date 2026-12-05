# File Persistence

This documentation was created with AI assistance.

The command-line app supports saving and loading the database as JSON. Enter
these commands at the query prompt:

| Command | Description |
| --- | --- |
| `:save <file>` | Save the current database to a file. |
| `:load <file>` | Load a database from a file, replacing the current database. |
| `:switch <file>` | Load a database from a file and switch to it. |

For example:

```text
:save points.json
:switch points.json
```

The same operations are available through the C++ API:

```cpp
FileHandler::save(database, "points.json");
FunctionDB loaded = FileHandler::load("points.json");
```
