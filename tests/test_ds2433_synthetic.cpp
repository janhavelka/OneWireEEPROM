// SPDX-License-Identifier: MIT
#include "Family23Cases.h"

int main() {
    // Maxim 10/10 pp. 6-10, 19. The private registry supplies the missing
    // current bound. No production configuration can select this test.
    pageVector(ProfileId::Ds2433, 0xe3, 0xdc73, 5000, 1000);
    pageFaults(ProfileId::Ds2433);
    return failures ? 1 : 0;
}
