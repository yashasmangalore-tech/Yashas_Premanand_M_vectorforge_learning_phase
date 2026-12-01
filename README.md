Mini-VectorForge
A small in-memory vector search engine in C++17. It stores vectors, finds the
top-k closest ones using L2, Cosine or Dot Product distance, and logs every
change to disk so the data can be recovered after a restart.
No external libraries are needed, only a C++17 compiler.

Requirements
A C++17 compiler: `g++` 7+ / `clang++` 5+ / MSVC 2017+
(Optional) CMake 3.10+

Build and run
Option A: plain g++ (simplest)
```bash
# CLI
g++ -std=c++17 -Wall -Wextra -o vectorforge main.cpp
./vectorforge 3 my.log l2

# Tests
g++ -std=c++17 -Wall -Wextra -o run_tests tests.cpp
./run_tests
```
Option B: CMake
```bash
cmake -S . -B build
cmake --build build
./build/vectorforge 3 my.log l2
./build/run_tests        # or: cd build && ctest
```
On Windows with MinGW, use `vectorforge.exe` / `run_tests.exe`.
Using the CLI
```
./vectorforge <dimension> <logfile> <metric>     (defaults: 3, vectorforge.log, l2)
```
Command	What it does
`INSERT <id> <v1> ... <vn>`	Add a vector (or update it if the ID exists)
`DELETE <id>`	Remove a vector
`SEARCH <k> <q1> ... <qn>`	Show the k closest vectors, closest first
`RECOVER`	Clear memory and rebuild it from the log file
`QUIT`	Exit
`METRIC <l2|cosine|dot>`	(extra) change the distance formula while running
`TRACE <ON|OFF>`	(bonus) print every vector visited during a search
Example session:
```
INSERT 1 1 0 0
INSERT 2 0 1 0
INSERT 3 1 1 0
SEARCH 2 1 0.1 0
DELETE 2
QUIT
```
Memory starts empty each time the program starts. Type `RECOVER` to load the
old data back from the log file.
File layout
File	Contains
`distance.h`	`DistanceMetric` interface, `L2Distance`, `CosineDistance`, `DotProductDistance`, `makeMetric()`
`vector_store.h`	`VectorStore`: ID to vector storage with validation
`search.h`	`SearchStrategy` interface, `BruteForceSearch`, visit callback (bonus)
`wal.h`	`WriteAheadLog`: append-only log file (RAII, not copyable)
`engine.h`	`Engine`: connects all of the above
`main.cpp`	The command-line interface
`tests.cpp`	Automated tests
Log file format
One line per change; plain text so you can open it in any editor:
```
1 INSERT 5 3 0.1 0.2 0.3     seq  INSERT  id  dimension  values...
2 DELETE 5                   seq  DELETE  id
```
