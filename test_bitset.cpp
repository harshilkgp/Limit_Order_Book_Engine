#include <iostream>
#include "fixed_bitset.hpp"

int main() {
    FixedBitset bs(200);
    bs.set(5);
    bs.set(70);
    bs.set(199);

    std::cout << "next_set(0) = " << bs.find_next_set(0) << " (expect 5)\n";
    std::cout << "next_set(6) = " << bs.find_next_set(6) << " (expect 70)\n";
    std::cout << "next_set(71) = " << bs.find_next_set(71) << " (expect 199)\n";
    std::cout << "next_set(200) = " << bs.find_next_set(200) << " (expect 200)\n";

    std::cout << "prev_set(199) = " << bs.find_prev_set(199) << " (expect 199)\n";
    std::cout << "prev_set(198) = " << bs.find_prev_set(198) << " (expect 70)\n";
    std::cout << "prev_set(69) = " << bs.find_prev_set(69) << " (expect 5)\n";
    std::cout << "prev_set(4) = " << bs.find_prev_set(4) << " (expect " << static_cast<size_t>(-1) << ")\n";

    return 0;
}