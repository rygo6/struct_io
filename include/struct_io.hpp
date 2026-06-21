#ifndef STRUCT_IO_HPP
#define STRUCT_IO_HPP

#include <bit>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace struct_io {

template <typename T>
using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

template <typename T>
struct is_allowed_scalar : std::false_type {};

template <> struct is_allowed_scalar<char> : std::true_type {};
template <> struct is_allowed_scalar<std::uint8_t> : std::true_type {};
template <> struct is_allowed_scalar<std::int8_t> : std::true_type {};
template <> struct is_allowed_scalar<std::uint16_t> : std::true_type {};
template <> struct is_allowed_scalar<std::int16_t> : std::true_type {};
template <> struct is_allowed_scalar<std::uint32_t> : std::true_type {};
template <> struct is_allowed_scalar<std::int32_t> : std::true_type {};
template <> struct is_allowed_scalar<std::uint64_t> : std::true_type {};
template <> struct is_allowed_scalar<std::int64_t> : std::true_type {};
template <> struct is_allowed_scalar<float> : std::true_type {};
template <> struct is_allowed_scalar<double> : std::true_type {};

template <typename T>
inline constexpr bool is_allowed_scalar_v = is_allowed_scalar<remove_cvref_t<T>>::value;

template <typename T>
inline constexpr bool is_allowed_field_v =
    is_allowed_scalar_v<T> ||
    (std::is_array_v<remove_cvref_t<T>> &&
        is_allowed_scalar_v<std::remove_all_extents_t<remove_cvref_t<T>>>);

template <typename T>
inline constexpr bool has_stable_scalar_representation_v =
    std::has_unique_object_representations_v<remove_cvref_t<T>> ||
    std::is_same_v<remove_cvref_t<T>, float> ||
    std::is_same_v<remove_cvref_t<T>, double>;

template <typename T>
inline constexpr bool has_stable_field_representation_v =
    has_stable_scalar_representation_v<T> ||
    (std::is_array_v<remove_cvref_t<T>> &&
        has_stable_scalar_representation_v<std::remove_all_extents_t<remove_cvref_t<T>>>);

} // namespace struct_io

#define SIO_STATIC_ASSERT(condition, message) static_assert((condition), message)

#define SIO_FIELD_TYPE(struct_type, field) \
    struct_io::remove_cvref_t<decltype(((struct_type *)nullptr)->field)>

#define SIO_ASSERT_TYPE_SIZE(type, expected_size) \
    SIO_STATIC_ASSERT(sizeof(type) == (expected_size), #type " has unexpected size")

#define SIO_ASSERT_TYPE_ALIGN(type, expected_align) \
    SIO_STATIC_ASSERT(alignof(type) == (expected_align), #type " has unexpected alignment")

#define SIO_ASSERT_STANDARD_LAYOUT(type) \
    SIO_STATIC_ASSERT(std::is_standard_layout_v<type>, #type " must be standard-layout")

#define SIO_ASSERT_TRIVIALLY_COPYABLE(type) \
    SIO_STATIC_ASSERT(std::is_trivially_copyable_v<type>, #type " must be trivially copyable")

#define SIO_ASSERT_DISK_TYPE(type) \
    SIO_ASSERT_STANDARD_LAYOUT(type); \
    SIO_ASSERT_TRIVIALLY_COPYABLE(type)

#define SIO_ASSERT_ALLOWED_FIELD_TYPE(struct_type, field) \
    SIO_STATIC_ASSERT(struct_io::is_allowed_field_v<SIO_FIELD_TYPE(struct_type, field)>, \
        #struct_type "." #field " uses a type that struct_io does not allow in disk structs"); \
    SIO_STATIC_ASSERT(struct_io::has_stable_field_representation_v<SIO_FIELD_TYPE(struct_type, field)>, \
        #struct_type "." #field " does not have a stable object representation")

#define SIO_ASSERT_FIELD_TYPE(struct_type, field, expected_type) \
    SIO_STATIC_ASSERT(std::is_same_v<SIO_FIELD_TYPE(struct_type, field), expected_type>, \
        #struct_type "." #field " has unexpected C++ type")

#define SIO_ASSERT_FIELD(struct_type, field, expected_offset, expected_size) \
    SIO_ASSERT_ALLOWED_FIELD_TYPE(struct_type, field); \
    SIO_STATIC_ASSERT(offsetof(struct_type, field) == (expected_offset), \
        #struct_type "." #field " has unexpected offset"); \
    SIO_STATIC_ASSERT(sizeof(((struct_type *)nullptr)->field) == (expected_size), \
        #struct_type "." #field " has unexpected size"); \
    SIO_STATIC_ASSERT((expected_offset) % alignof(SIO_FIELD_TYPE(struct_type, field)) == 0, \
        #struct_type "." #field " expected offset does not satisfy field alignment")

#define SIO_ASSERT_FIELD_EX(struct_type, field, expected_offset, expected_size, expected_type) \
    SIO_ASSERT_FIELD_TYPE(struct_type, field, expected_type); \
    SIO_ASSERT_FIELD(struct_type, field, expected_offset, expected_size)

#define SIO_ASSERT_STRUCT(struct_type, expected_size, expected_align) \
    SIO_ASSERT_DISK_TYPE(struct_type); \
    SIO_STATIC_ASSERT(sizeof(struct_type) == (expected_size), \
        #struct_type " has unexpected size"); \
    SIO_STATIC_ASSERT(alignof(struct_type) == (expected_align), \
        #struct_type " has unexpected alignment"); \
    SIO_STATIC_ASSERT((expected_size) % (expected_align) == 0, \
        #struct_type " expected size is not a multiple of expected alignment")

#define SIO_ASSERT_NO_TAIL_PADDING(struct_type, last_field) \
    SIO_STATIC_ASSERT( \
        offsetof(struct_type, last_field) + sizeof(((struct_type *)nullptr)->last_field) == sizeof(struct_type), \
        #struct_type " has unexpected tail padding")

#define SIO_PAD(name, size) std::uint8_t name[size]

#define SIO_ASSERT_PAD(struct_type, field, expected_offset, expected_size) \
    SIO_ASSERT_FIELD_EX(struct_type, field, expected_offset, expected_size, std::uint8_t[expected_size])

#define SIO_ASSERT_ARRAY_FIELD(struct_type, field, expected_offset, expected_count, element_type) \
    SIO_ASSERT_FIELD_EX(struct_type, field, expected_offset, (expected_count) * sizeof(element_type), element_type[expected_count]); \
    SIO_STATIC_ASSERT(sizeof(((struct_type *)nullptr)->field[0]) == sizeof(element_type), \
        #struct_type "." #field " has unexpected element size"); \
    SIO_STATIC_ASSERT(sizeof(((struct_type *)nullptr)->field) / sizeof(((struct_type *)nullptr)->field[0]) == (expected_count), \
        #struct_type "." #field " has unexpected element count")

#if CHAR_BIT != 8
#error "struct_io requires 8-bit bytes"
#endif

SIO_ASSERT_TYPE_SIZE(std::uint8_t, 1);
SIO_ASSERT_TYPE_SIZE(std::int8_t, 1);
SIO_ASSERT_TYPE_SIZE(std::uint16_t, 2);
SIO_ASSERT_TYPE_SIZE(std::int16_t, 2);
SIO_ASSERT_TYPE_SIZE(std::uint32_t, 4);
SIO_ASSERT_TYPE_SIZE(std::int32_t, 4);
SIO_ASSERT_TYPE_SIZE(std::uint64_t, 8);
SIO_ASSERT_TYPE_SIZE(std::int64_t, 8);
SIO_ASSERT_TYPE_SIZE(float, 4);
SIO_ASSERT_TYPE_SIZE(double, 8);

SIO_ASSERT_TYPE_ALIGN(std::uint8_t, 1);
SIO_ASSERT_TYPE_ALIGN(std::int8_t, 1);
SIO_ASSERT_TYPE_ALIGN(std::uint16_t, 2);
SIO_ASSERT_TYPE_ALIGN(std::int16_t, 2);
SIO_ASSERT_TYPE_ALIGN(std::uint32_t, 4);
SIO_ASSERT_TYPE_ALIGN(std::int32_t, 4);
SIO_ASSERT_TYPE_ALIGN(std::uint64_t, 8);
SIO_ASSERT_TYPE_ALIGN(std::int64_t, 8);
SIO_ASSERT_TYPE_ALIGN(float, 4);
SIO_ASSERT_TYPE_ALIGN(double, 8);

static_assert(!struct_io::is_allowed_scalar_v<bool>,
    "struct_io must not allow native bool in disk structs");
static_assert(!struct_io::is_allowed_scalar_v<long>,
    "struct_io must not allow native long in disk structs");
static_assert(!struct_io::is_allowed_scalar_v<unsigned long>,
    "struct_io must not allow native unsigned long in disk structs");
static_assert(!struct_io::is_allowed_scalar_v<std::size_t>,
    "struct_io must not allow size_t in disk structs");

static_assert(std::numeric_limits<float>::is_iec559,
    "struct_io requires IEEE-754 binary32 float");
static_assert(std::numeric_limits<double>::is_iec559,
    "struct_io requires IEEE-754 binary64 double");
static_assert(std::numeric_limits<float>::radix == 2 &&
    std::numeric_limits<float>::digits == 24 &&
    std::numeric_limits<float>::max_exponent == 128,
    "struct_io requires IEEE-754 binary32 float");
static_assert(std::numeric_limits<double>::radix == 2 &&
    std::numeric_limits<double>::digits == 53 &&
    std::numeric_limits<double>::max_exponent == 1024,
    "struct_io requires IEEE-754 binary64 double");
static_assert(std::endian::native == std::endian::little,
    "struct_io currently requires a little-endian host");

#endif
