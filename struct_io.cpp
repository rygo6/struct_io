#include <cstdio>
#include <cinttypes>
#include <cstring>

#include "struct_io.hpp"

using SioBool32 = std::uint32_t;
#define SIO_FALSE 0u
#define SIO_TRUE  1u

using SioFlags32 = std::uint32_t;
#define SIO_KIND_FLAG_A 0x00000001u
#define SIO_KIND_FLAG_B 0x00000002u
#define SIO_KIND_FLAG_C 0x00000004u

using SioFlags64 = std::uint64_t;
#define SIO_EXT_FLAG_LO 0x0000000000000001ull
#define SIO_EXT_FLAG_HI 0x8000000000000000ull

using SioKind32 = std::uint32_t;
#define SIO_KIND_NONE  0u
#define SIO_KIND_ALPHA 1u
#define SIO_KIND_BETA  2u
#define SIO_KIND_GAMMA 3u

#define SIO_RECORD_MAGIC   0x52454330u
#define SIO_RECORD_VERSION 1u

struct SioRecord {
    std::uint32_t magic;
    std::uint32_t version;

    std::uint64_t u64;
    std::int64_t  i64;
    double        f64;
    SioFlags64    ext_flags;

    std::uint32_t u32;
    std::int32_t  i32;
    float         f32;
    SioFlags32    flags;
    SioBool32     active;
    SioKind32     kind;

    std::uint16_t u16;
    std::int16_t  i16;

    std::uint8_t  u8;
    std::int8_t   i8;
    SIO_PAD(_pad0, 2);

    char          name[16];
    double        coords[3];
};

SIO_ASSERT_FIELD(SioRecord, magic, 0, 4);
SIO_ASSERT_FIELD(SioRecord, version, 4, 4);
SIO_ASSERT_FIELD(SioRecord, u64, 8, 8);
SIO_ASSERT_FIELD(SioRecord, i64, 16, 8);
SIO_ASSERT_FIELD(SioRecord, f64, 24, 8);
SIO_ASSERT_FIELD(SioRecord, ext_flags, 32, 8);
SIO_ASSERT_FIELD(SioRecord, u32, 40, 4);
SIO_ASSERT_FIELD(SioRecord, i32, 44, 4);
SIO_ASSERT_FIELD(SioRecord, f32, 48, 4);
SIO_ASSERT_FIELD(SioRecord, flags, 52, 4);
SIO_ASSERT_FIELD(SioRecord, active, 56, 4);
SIO_ASSERT_FIELD(SioRecord, kind, 60, 4);
SIO_ASSERT_FIELD(SioRecord, u16, 64, 2);
SIO_ASSERT_FIELD(SioRecord, i16, 66, 2);
SIO_ASSERT_FIELD(SioRecord, u8, 68, 1);
SIO_ASSERT_FIELD(SioRecord, i8, 69, 1);
SIO_ASSERT_PAD(SioRecord, _pad0, 70, 2);
SIO_ASSERT_ARRAY_FIELD(SioRecord, name, 72, 16, char);
SIO_ASSERT_ARRAY_FIELD(SioRecord, coords, 88, 3, double);
SIO_ASSERT_STRUCT(SioRecord, 112, 8);
SIO_ASSERT_NO_TAIL_PADDING(SioRecord, coords);

static const char *PATH = "record.bin";

int main() {
    SioRecord out = {
        .magic     = SIO_RECORD_MAGIC,
        .version   = SIO_RECORD_VERSION,
        .u64       = 0xDEADBEEFCAFEBABEull,
        .i64       = -1234567890123LL,
        .f64       = 3.141592653589793,
        .ext_flags = SIO_EXT_FLAG_LO | SIO_EXT_FLAG_HI,
        .u32       = 0xFEEDF00Du,
        .i32       = -42,
        .f32       = 2.71828f,
        .flags     = SIO_KIND_FLAG_A | SIO_KIND_FLAG_C,
        .active    = SIO_TRUE,
        .kind      = SIO_KIND_BETA,
        .u16       = 0xABCD,
        .i16       = -123,
        .u8        = 0xFF,
        .i8        = -7,
        ._pad0     = {},
        .name      = "hello world",
        .coords    = { 1.0, 2.5, -7.25 },
    };

    FILE *fw = std::fopen(PATH, "wb");
    if (!fw) { std::perror("fopen write"); return 1; }
    if (std::fwrite(&out, sizeof out, 1, fw) != 1) { std::perror("fwrite"); std::fclose(fw); return 1; }
    std::fclose(fw);

    SioRecord in{};
    FILE *fr = std::fopen(PATH, "rb");
    if (!fr) { std::perror("fopen read"); return 1; }
    if (std::fread(&in, sizeof in, 1, fr) != 1) { std::perror("fread"); std::fclose(fr); return 1; }
    std::fclose(fr);

    if (in.magic != SIO_RECORD_MAGIC) {
        std::printf("FAIL: bad magic 0x%08" PRIx32 "\n", in.magic);
        return 1;
    }
    if (in.version != SIO_RECORD_VERSION) {
        std::printf("FAIL: bad version %" PRIu32 "\n", in.version);
        return 1;
    }

    std::printf("magic     = 0x%08" PRIx32 "\n", in.magic);
    std::printf("version   = %" PRIu32 "\n", in.version);
    std::printf("u64       = 0x%016" PRIx64 "\n", in.u64);
    std::printf("i64       = %" PRId64 "\n", in.i64);
    std::printf("f64       = %.15f\n", in.f64);
    std::printf("ext_flags = 0x%016" PRIx64 "\n", in.ext_flags);
    std::printf("u32       = 0x%08" PRIx32 "\n", in.u32);
    std::printf("i32       = %" PRId32 "\n", in.i32);
    std::printf("f32       = %f\n", in.f32);
    std::printf("flags     = 0x%08" PRIx32 "\n", in.flags);
    std::printf("active    = %s\n", in.active ? "true" : "false");
    std::printf("kind      = %" PRIu32 "\n", in.kind);
    std::printf("u16       = 0x%04" PRIx16 "\n", in.u16);
    std::printf("i16       = %" PRId16 "\n", in.i16);
    std::printf("u8        = 0x%02" PRIx8 "\n", in.u8);
    std::printf("i8        = %" PRId8 "\n", in.i8);
    std::printf("name      = %s\n", in.name);
    std::printf("coords    = %f, %f, %f\n", in.coords[0], in.coords[1], in.coords[2]);

    if (std::memcmp(&out, &in, sizeof out) == 0)
        std::printf("OK: roundtrip matches (%zu bytes)\n", sizeof out);
    else
        std::printf("FAIL: roundtrip mismatch\n");

    return 0;
}
