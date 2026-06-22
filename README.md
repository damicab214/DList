# DList

Doubly-linked list in C++20 with optional structured file logging. Ownership model uses `unique_ptr` for forward links and raw back-pointers, with iterative destruction to avoid stack overflow on large lists.

## Files

| File | Role |
|---|---|
| `DList.h` | Template doubly-linked list (`Element<T>`, `DList<T>`) |
| `FileLogger.h` | Callable logger that writes timestamped `.dat` files |
| `main.cpp` | Edge-case tests, stress/perf tests, usage demo |

## Build

```sh
cmake -B build && cmake --build build
./build/DList
```

Requires C++20 and CMake 4.0+.

## API

```cpp
DList<T> list;                          // debug=false by default
DList<T> list(true);                    // enable logging
list.SetLogger(FileLogger("./log/"));   // attach file logger

list.PushFront(value);
list.PushBack(value);
list.PushAfter(value, dst);             // throws out_of_range if dst not found
list.PushBefore(value, dst);            // throws out_of_range if dst not found

T v = list.PopFront();                  // throws if empty
T v = list.PopBack();                   // throws if empty
T v = list.PopSelect(needle);           // throws if not found

T h = list.Head();                      // throws if empty
T t = list.Tail();                      // throws if empty

Element<T>* p = list.Find(value);       // returns nullptr if not found; O(N/2) worst case
list.Print();                           // emits each node via logger

int  n    = list.Count();
size_t sz = list.Size();                // bytes occupied by nodes
```

`T` must expose a `name` member (used in log output) and `operator==`.

## Logging

`FileLogger` is a callable object matching the logger signature. Constructed with an output directory; creates it if missing and writes one timestamped `.dat` file per run.

```cpp
list.SetLogger(FileLogger("./log/BiDirectional/"));
```

Log lines:

```
[2026-06-22 10:00:00][PushBack][success] - Widget | 0x600003a0c090 | 0x0 | 0x0
```
