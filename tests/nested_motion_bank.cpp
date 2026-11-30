// Authored, little-endian RTPK with two members and one 16-bit user table.
#include "bed/bedpfh.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" void ror_assert(const char* file, int line, const char* expression) {
    std::fprintf(stderr, "%s:%d %s\n", file, line, expression);
    std::abort();
}

int main() {
    alignas(BedPfhHeader) unsigned char raw[132]{};
    auto put = [&](unsigned offset, unsigned value, unsigned width) {
        for (unsigned i = 0; i < width; ++i)
            raw[offset + i] = static_cast<unsigned char>(value >> (8 * i));
    };
    std::memcpy(raw, "RTPK", 4);
    put(4, sizeof(raw), 4);
    put(10, 0xc013, 2);
    put(12, 32, 2);
    put(14, 2, 2);
    put(16, 11, 4);
    put(32, 4, 4);
    put(36, 4, 4);
    put(40, 96, 4);
    put(44, 128, 4);
    put(48, 0x1007, 2);
    put(50, 0x2ffe, 2);
    std::memcpy(raw + 52, "alpha\0beta", 11);
    std::memcpy(raw + 96, "TEST", 4);
    std::memcpy(raw + 128, "ONLY", 4);

    BedPfh bank(raw);
    if (!bank.checkID() || bank.getNumFile() != 2 || bank.getSize() != 132 ||
        (bank.getFlags() & 0xffff) != 0xc013 || bank.getNameSize() != 11 ||
        bank.getIndex("alpha") != 0 || bank.getIndex("beta") != 1 || bank.getIndex("missing") != -1)
        return 1;
    const char* names[] = {"alpha", "beta"};
    const char* payloads[] = {"TEST", "ONLY"};
    const int words[] = {0x1007, 0x2ffe};
    const int indices[] = {7, 4094};
    for (int i = 0; i < 2; ++i) {
        if (std::strcmp(bank.getName(i), names[i]) || bank.getFileOffset(i) != 96 + 32 * i ||
            bank.getFileSize(i) != 4 || std::memcmp(bank.getFileTop(i), payloads[i], 4) ||
            bank.getUserData(i) != words[i] || (bank.getUserData(i) & 0xfff) != indices[i])
            return 1;
    }
    return 0;
}
