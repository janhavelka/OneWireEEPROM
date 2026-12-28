// SPDX-License-Identifier: MIT
#pragma once

/// @file
/// Ordinary memory range utilities, explicit byte codecs and application CRC32.

#include "OneWireEEPROM/Memory.h"

#include <cstring>
#include <limits>
#include <type_traits>

namespace onewireeeprom {

/// Byte order of a stored scalar.
enum class ByteOrder {
    Little, ///< Least significant byte at the lowest address.
    Big     ///< Most significant byte at the lowest address.
};

/// @param profile Exact compiled part.
/// @param region Ordinary partition in chip coordinates.
/// @param span Whole request relative to the partition, including an empty request.
/// @return Range status or InvalidArgument if nonempty data crosses a programming unit.
inline Status checkSingleUnit(const Profile& profile, Region region, Range span) noexcept {
    if (region.kind != RegionKind::Ordinary)
        return Status::Error(Err::InvalidArgument, "Expected ordinary memory");
    Unit first{};
    const auto status = nextUnit(profile, region, span.offset, span.length, Boundary::Programming, first);
    if (!status.ok()) return status;
    return first.slice.length == span.length ? status :
        Status::Error(Err::InvalidArgument, "Range crosses a programming unit");
}

/// @param state Raw CRC32/ISO-HDLC state, initially FFFFFFFFh.
/// @param data Borrowed bytes, null only if length is zero.
/// @param length Number of bytes to add.
/// @return Unfinalized state for the next chunk.
inline std::uint32_t crc32Update(std::uint32_t state, const std::uint8_t* data,
                                std::size_t length) noexcept {
    for (std::size_t i = 0; i < length; ++i) {
        state ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            state = (state >> 1) ^ ((state & 1u) ? 0xedb88320u : 0u);
    }
    return state;
}

/// @param data Borrowed bytes, null only if length is zero.
/// @param length Number of bytes.
/// @return Finalized application CRC32/ISO-HDLC, zero for empty input.
inline std::uint32_t crc32(const std::uint8_t* data, std::size_t length) noexcept {
    return crc32Update(0xffffffffu, data, length) ^ 0xffffffffu;
}

/// @tparam T Candidate C++ scalar type.
/// @return Whether T supports the fixed-width integer, bool or IEEE 754 codec on this host.
template<class T>
bool scalarEncodingSupported() noexcept {
    if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        constexpr bool single = std::is_same_v<T, float>;
        using Bits = std::conditional_t<single, std::uint32_t, std::uint64_t>;
        if constexpr (sizeof(T) == sizeof(Bits) && std::numeric_limits<T>::is_iec559 &&
                      std::numeric_limits<T>::radix == 2 &&
                      std::numeric_limits<T>::digits == (single ? 24 : 53) &&
                      std::numeric_limits<T>::max_exponent == (single ? 128 : 1024)) {
            // Check that copying bits to the integer preserves their significance.
            constexpr auto probe = single ? static_cast<T>(0x1.82a4c6p+0f) : static_cast<T>(0x1.123456789abcdp+0);
            Bits bits{};
            std::memcpy(&bits, &probe, sizeof bits);
            return bits == (single ? 0x3fc15263u : 0x3ff123456789abcdull);
        }
        return false;
    }
    return std::is_same_v<T, bool> ||
           std::is_same_v<T, std::uint8_t> || std::is_same_v<T, std::int8_t> ||
           std::is_same_v<T, std::uint16_t> || std::is_same_v<T, std::int16_t> ||
           std::is_same_v<T, std::uint32_t> || std::is_same_v<T, std::int32_t> ||
           std::is_same_v<T, std::uint64_t> || std::is_same_v<T, std::int64_t>;
}

/// @tparam Order Explicit storage byte order.
/// @tparam T Fixed-width integer, bool, float or double.
/// @param value Source scalar. Floating-point bits are copied directly.
/// @param bytes Destination of sizeof(T) bytes, or one byte for bool.
/// @return UnsupportedProfile for an unsupported representation. Failure leaves bytes unchanged.
template<ByteOrder Order, class T>
Status encodeScalar(const T& value, std::uint8_t* bytes) noexcept {
    static_assert(Order == ByteOrder::Little || Order == ByteOrder::Big, "Invalid byte order");
    if (!scalarEncodingSupported<T>()) return Status::Error(Err::UnsupportedProfile, "Unsupported scalar encoding");
    if constexpr (std::is_same_v<T, bool>) {
        bytes[0] = value ? 1 : 0;
    } else if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t)) {
        using Bits = std::make_unsigned_t<T>;
        const auto bits = static_cast<std::uint64_t>(static_cast<Bits>(value));
        for (std::size_t i = 0; i < sizeof(T); ++i)
            bytes[Order == ByteOrder::Little ? i : sizeof(T) - 1 - i] =
                static_cast<std::uint8_t>(bits >> (8 * i));
    } else if constexpr (std::is_same_v<T, float> && sizeof(T) == sizeof(std::uint32_t)) {
        std::uint32_t bits{};
        std::memcpy(&bits, &value, sizeof bits);
        return encodeScalar<Order>(bits, bytes);
    } else if constexpr (std::is_same_v<T, double> && sizeof(T) == sizeof(std::uint64_t)) {
        std::uint64_t bits{};
        std::memcpy(&bits, &value, sizeof bits);
        return encodeScalar<Order>(bits, bytes);
    }
    return Status::Ok();
}

/// @tparam Order Explicit storage byte order.
/// @tparam T Fixed-width integer, bool, float or double.
/// @param bytes Source of sizeof(T) bytes, or one byte for bool.
/// @param value Destination scalar. Any nonzero bool byte decodes as true.
/// @return UnsupportedProfile for an unsupported representation. Failure leaves value unchanged.
template<ByteOrder Order, class T>
Status decodeScalar(const std::uint8_t* bytes, T& value) noexcept {
    static_assert(Order == ByteOrder::Little || Order == ByteOrder::Big, "Invalid byte order");
    if (!scalarEncodingSupported<T>()) return Status::Error(Err::UnsupportedProfile, "Unsupported scalar encoding");
    if constexpr (std::is_same_v<T, bool>) {
        value = bytes[0] != 0;
    } else if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t)) {
        std::uint64_t bits{};
        for (std::size_t i = 0; i < sizeof(T); ++i)
            bits |= std::uint64_t{bytes[Order == ByteOrder::Little ? i : sizeof(T) - 1 - i]} << (8 * i);
        if constexpr (std::is_signed_v<T>) {
            using Bits = std::make_unsigned_t<T>;
            if (bits > static_cast<Bits>(std::numeric_limits<T>::max())) {
                value = static_cast<T>(-1 - static_cast<T>(static_cast<Bits>(~bits)));
                return Status::Ok();
            }
        }
        value = static_cast<T>(bits);
    } else if constexpr (std::is_same_v<T, float> && sizeof(T) == sizeof(std::uint32_t)) {
        std::uint32_t bits{};
        const auto status = decodeScalar<Order>(bytes, bits);
        if (status.ok()) std::memcpy(&value, &bits, sizeof bits);
        return status;
    } else if constexpr (std::is_same_v<T, double> && sizeof(T) == sizeof(std::uint64_t)) {
        std::uint64_t bits{};
        const auto status = decodeScalar<Order>(bytes, bits);
        if (status.ok()) std::memcpy(&value, &bits, sizeof bits);
        return status;
    }
    return Status::Ok();
}

} // namespace onewireeeprom
