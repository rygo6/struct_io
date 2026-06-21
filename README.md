# struct_io

`struct_io` is a single-header C11 helper for writing fixed-layout records
directly to disk only when the compiler and host satisfy an explicit binary
layout contract.

The library header is `include/struct_io.h`.

A persisted struct must declare and verify:

- fixed-width scalar types only
- no native `bool`, pointers, or native enums in the disk format
- host endianness
- byte width
- integer, float, and double sizes
- IEEE-754 floating-point support
- struct size and alignment
- every field offset
- every field size
- every padding byte as an explicit named field

If any rule stops being true, the build fails at compile time.

## Build

```sh
make
make test
```

`make test` writes `record.bin`, reads it back, validates the record header, and
checks that the bytes round-trip exactly.

## Using The Header

Include the library:

```c
#include "struct_io.h"
```

Define your disk struct using fixed-width fields and explicit padding:

```c
typedef struct MyRecord {
    uint32_t magic;
    uint32_t version;
    uint64_t id;
    uint8_t  tag;
    SIO_PAD(_pad0, 7);
} MyRecord;
```

Assert the exact layout immediately below the declaration:

```c
SIO_ASSERT_FIELD(MyRecord, magic, 0, 4);
SIO_ASSERT_FIELD(MyRecord, version, 4, 4);
SIO_ASSERT_FIELD(MyRecord, id, 8, 8);
SIO_ASSERT_FIELD(MyRecord, tag, 16, 1);
SIO_ASSERT_PAD(MyRecord, _pad0, 17, 7);
SIO_ASSERT_STRUCT(MyRecord, 24, 8);
SIO_ASSERT_NO_TAIL_PADDING(MyRecord, _pad0);
```

Rules for schema declarations:

- use `uint*_t` and `int*_t` for integers
- use fixed-width integer aliases for booleans, flags, and enum-like values
- use `float` and `double` only under the host checks in `struct_io.h`
- use fixed-size arrays, not pointers
- make padding explicit with `SIO_PAD` fields
- assert each member with `SIO_ASSERT_FIELD` or `SIO_ASSERT_ARRAY_FIELD`
- assert the total struct with `SIO_ASSERT_STRUCT`

This does not make native struct dumping a universal file format. It makes it a
checked contract for hosts that match the declared representation. If you need a
cross-endian or ABI-independent file format, encode/decode fields manually.
