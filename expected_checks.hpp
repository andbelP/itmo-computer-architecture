#include <iostream>

#define CHECK_EXPECTED(EXPECTED)           \
    do {                                   \
        if (!EXPECTED) {                   \
            std::cerr << EXPECTED.error(); \
            return 1;                      \
        }                                  \
    } while (0);