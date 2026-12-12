#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

class CBuffer {
public:
    CBuffer() = default;
    explicit CBuffer(size_t size) : m_data(size) {
    }

    static CBuffer Request(std::initializer_list<uint8_t> head, size_t size); // zero-padded up to size

    uint8_t* Data() {
        return m_data.data();
    }

    const uint8_t* Data() const {
        return m_data.data();
    }

    const uint8_t* At(size_t offset) const {
        return m_data.data() + offset;
    }

    size_t Size() const {
        return m_data.size();
    }

    uint8_t& operator[](size_t offset) {
        return m_data[offset];
    }

    uint8_t operator[](size_t offset) const {
        return m_data[offset];
    }

    void Clear();

    uint16_t U16(size_t offset) const; // little-endian
    uint32_t U32(size_t offset) const;
    uint64_t U64(size_t offset) const;

    std::string Ascii(size_t offset, size_t length) const;      // trimmed, non-printable bytes become spaces
    std::string AtaString(size_t offset, size_t length) const;  // the same with swapped bytes in every word
    std::string Token(size_t offset, size_t maxLength) const;   // up to the first space or non-printable byte
    ptrdiff_t Find(const char* pText) const;                    // offset or -1

    bool IsBlank() const {
        return IsBlank(m_data.data(), m_data.size());
    }
    static bool IsBlank(const uint8_t* pData, size_t length); // only 00h or only FFh

    std::string HexDump() const; // address, hex bytes and ASCII, 16 per row

private:
    static bool IsPrintable(uint8_t byte);
    static char ToPrintable(uint8_t byte); // other bytes become spaces

    std::vector<uint8_t> m_data;
};
