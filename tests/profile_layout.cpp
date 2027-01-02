// SPDX-License-Identifier: MIT
#include <OneWireEEPROM/OneWireEEPROM.h>
#include <cstddef>
#include <cstdio>

using namespace onewireeeprom;

int main() {
    std::printf("Profile %zu %zu %zu %zu\n", sizeof(Profile), alignof(Profile),
                offsetof(Profile, idleNa), offsetof(Profile, residual));
    std::printf("LinePart %zu %zu %zu\n", sizeof(LinePart), alignof(LinePart), offsetof(LinePart, idleUa));
    std::printf("MemoryRequest %zu %zu %zu %zu\n", sizeof(MemoryRequest), alignof(MemoryRequest),
                offsetof(MemoryRequest, span), offsetof(MemoryRequest, gapUs));
    std::printf("Options %zu %zu %zu %zu %zu %zu %zu\n", offsetof(Profile, checkRegisters),
                offsetof(Profile, pairedReads), offsetof(Profile, eprom), offsetof(Profile, requiresPopulation),
                offsetof(Profile, copyLockBytes), offsetof(LinePart, external), offsetof(MemoryRequest, hopLimit));
    std::printf("MemoryGrant %zu %zu %zu\n", sizeof(MemoryGrant), alignof(MemoryGrant),
                offsetof(MemoryGrant, allowed));
    std::printf("CopyLock %zu %zu\n", sizeof(CopyLock), offsetof(CopyLock, code));
    std::printf("Ds2430aRead %zu %zu\n", sizeof(Ds2430aRead), offsetof(Ds2430aRead, lockAcquisitions));
}
