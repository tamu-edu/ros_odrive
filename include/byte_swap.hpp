#ifndef BYTE_SWAP_HPP
#define BYTE_SWAP_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstring>
#include <type_traits>

#if !__cpp_lib_byteswap
namespace std {
// This will be added in C++23 but we backport it here
template<typename T>
constexpr T byteswap(T n) noexcept {
    static_assert(std::has_unique_object_representations_v<T>, 
        "T may not have padding bits");
    std::array<std::byte, sizeof(T)> as_arr{};
    std::memcpy(as_arr.data(), &n, sizeof(T));
    std::reverse(as_arr.begin(), as_arr.end());
    std::memcpy(&n, as_arr.data(), sizeof(T));
    return n;
}
}
#endif // !__cpp_lib_byteswap

template<std::endian endianness, typename T>
T maybe_byteswap(T val) {
    if constexpr (std::endian::native == endianness) {
        return val;
    } else {
        return std::byteswap(val);
    }
}

template<typename T>
T read_le(const unsigned char* buf) {
    T val;
    std::memcpy(&val, buf, sizeof(T));
    return maybe_byteswap<std::endian::little>(val);
}

template<typename T>
void write_le(const T& val, unsigned char* buf) {
    const T converted = maybe_byteswap<std::endian::little>(val);
    std::memcpy(buf, &converted, sizeof(T));
}

#endif // BYTE_SWAP_HPP
