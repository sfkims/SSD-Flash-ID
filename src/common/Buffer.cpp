#include "common/Buffer.h"

#include "common/Text.h"

#include <algorithm>
#include <cstring>

CBuffer CBuffer::Request(std::initializer_list<uint8_t> head, size_t size) {
    CBuffer buffer(size);
    std::copy(head.begin(), head.end(), buffer.m_data.begin());
    return buffer;
}

void CBuffer::Clear() {
    std::fill(m_data.begin(), m_data.end(), uint8_t(0));
}

uint16_t CBuffer::U16(size_t offset) const {
    return static_cast<uint16_t>(m_data[offset] | (m_data[offset + 1] << 8));
}

uint32_t CBuffer::U32(size_t offset) const {
    return U16(offset) | (uint32_t(U16(offset + 2)) << 16);
}

uint64_t CBuffer::U64(size_t offset) const {
    return U32(offset) | (uint64_t(U32(offset + 4)) << 32);
}

std::string CBuffer::Ascii(size_t offset, size_t length) const {
    std::string text;
    for (size_t i = offset; i < offset + length && i < m_data.size(); ++i) {
        text.push_back(ToPrintable(m_data[i]));
    }
    return CText::Trim(text);
}

std::string CBuffer::AtaString(size_t offset, size_t length) const {
    std::string text;
    for (size_t i = offset; i + 1 < offset + length && i + 1 < m_data.size(); i += 2) {
        text.push_back(ToPrintable(m_data[i + 1]));
        text.push_back(ToPrintable(m_data[i]));
    }
    return CText::Trim(text);
}

std::string CBuffer::Token(size_t offset, size_t maxLength) const {
    std::string text;
    for (size_t i = offset; i < m_data.size() && text.size() < maxLength; ++i) {
        if (m_data[i] == ' ' || !IsPrintable(m_data[i])) {
            break;
        }
        text.push_back(static_cast<char>(m_data[i]));
    }
    return text;
}

ptrdiff_t CBuffer::Find(const char* pText) const {
    const auto isEqual = [](uint8_t byte, char c) {
        return byte == static_cast<uint8_t>(c);
    };

    const auto it = std::search(m_data.begin(), m_data.end(), pText, pText + std::strlen(pText), isEqual);
    return it == m_data.end() ? -1 : it - m_data.begin();
}

bool CBuffer::IsBlank(const uint8_t* pData, size_t length) {
    const uint8_t first = length > 0 ? pData[0] : 0x00;
    if (first != 0x00 && first != 0xFF) {
        return false;
    }
    return std::all_of(pData, pData + length, [first](uint8_t byte) {
        return byte == first;
    });
}

std::string CBuffer::HexDump() const {
    std::string out;
    for (size_t row = 0; row < m_data.size(); row += 16) {
        out += CText::Format("%04X  ", static_cast<unsigned>(row));
        std::string ascii;
        for (size_t i = row; i < row + 16; ++i) {
            if (i < m_data.size()) {
                out += CText::Format("%02X ", static_cast<unsigned>(m_data[i]));
                ascii.push_back(IsPrintable(m_data[i]) ? static_cast<char>(m_data[i]) : '.');
            }
            else {
                out += "   ";
            }

            if (i == row + 7) {
                out.push_back(' ');
            }
        }
        out += " |" + ascii + "|\n";
    }
    return out;
}

bool CBuffer::IsPrintable(uint8_t byte) {
    return byte >= 0x20 && byte <= 0x7E;
}

char CBuffer::ToPrintable(uint8_t byte) {
    return IsPrintable(byte) ? static_cast<char>(byte) : ' ';
}
