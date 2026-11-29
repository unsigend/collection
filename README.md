<p align="center">
    <img src="assets/logo.png" alt="collection logo" style="width: 100%; height: 320px;">
</p>

# collection

**v2.0.0** (in progress)

A high-performance, optimized C data structure library.

**Requires:** GCC or Clang, GNU Make, and a standard C library.

## Structures in v2.0.0

**12** containers are implemented. Headers live in `include/`.

| Module | Header | Kind |
| --- | --- | --- |
| `dys` | [`dys.h`](include/dys.h) | Dynamic binary-safe string |
| `dvec` | [`dvec.h`](include/dvec.h) | Generic dynamic array |
| `slist` | [`slist.h`](include/slist.h) | Singly linked list |
| `dlist` | [`dlist.h`](include/dlist.h) | Doubly linked list |
| `ringbuf` | [`ringbuf.h`](include/ringbuf.h) | Circular ring over a caller buffer |
| `deque` | [`deque.h`](include/deque.h) | Ring-buffer double-ended queue |
| `stack` | [`stack.h`](include/stack.h) | LIFO over `dvec` |
| `queue` | [`queue.h`](include/queue.h) | FIFO over `deque` |
| `dict` | [`dict.h`](include/dict.h) | Chained hash table |
| `set` | [`set.h`](include/set.h) | Hash set over `dict` |
| `heap` | [`heap.h`](include/heap.h) | Binary heap / priority queue |
| `skiplist` | [`skiplist.h`](include/skiplist.h) | Ordered skiplist with span and rank |

Helpers (not counted above): [`hash.h`](include/hash.h) (WyHash, SipHash) and [`utils.h`](include/utils.h).

## Layout

| Path | Role |
| --- | --- |
| `include/` | Public headers |
| `src/` | Implementations |
| `test/external/` | utest framework |
| `test/cases/` | Tests and (later) benchmarks |

## Usage

Include the header for the container you need, initialize it, then `*_free` when done. Link `-lcollection`.

```c
#include <dvec.h>

int main(void)
{
    struct dvec v;
    int x = 42;

    if (dvec_init(&v, sizeof(int), 8) != 0)
        return 1;

    dvec_pushb(&v, &x);
    dvec_free(&v);
    return 0;
}
```

```bash
gcc -I./include your_program.c -L./lib -lcollection -o your_program
```

One-module tests: `make test-dvec`, `make test-dict`, and so on.

## Build

```bash
make lib          # build lib/libcollection.a
make test         # build and run tests
make all          # build the library and run tests
```

## Make targets

```
make all            - Build the library and run all tests
make lib            - Build the library
make test           - Build and run all tests
make test-NAME      - Build and run tests for a specific module
make bench-NAME     - Build and run a specific module bench
make clean          - Clean the build artifacts
make flags          - Show the compile and link flags
make clang          - Run clang to generate compile commands
make format         - Format the code
make docker         - Run Docker container with development environment
make line           - Count source lines in include and src
```

Running `make` with no target shows the same usage.

## Contributing

Bug reports and patches are welcome. Open an issue to discuss larger changes, then fork and submit a pull request.

## Copyright

Copyright © 2026-2027 Yixiang Qiu. Licensed under the GNU General Public License v3.0 or later.
