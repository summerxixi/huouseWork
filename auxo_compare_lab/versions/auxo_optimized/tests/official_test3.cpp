#include "official_test3.h"

#include <fstream>
#include <iostream>
#include <string>

namespace pet {

Test3::Test3() {}

void Test3::solution() {
    using clock = std::chrono::steady_clock;

    for (const auto &fname : files) {
        std::ifstream in(fname);
        if (!in) {
            std::cerr << "Failed to open file: " << fname << "\n";
            continue;
        }

        int u, v;
        uint64_t w;
        size_t count = 0;

        auto t1 = clock::now();
        while (in >> u >> v >> w) {
            auxo.insert(u, v, w);
            ++count;
        }
        auto t2 = clock::now();

        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_us = count ? static_cast<double>(us) / count : 0.0;

        std::cout << "File: " << fname << " - Inserted " << count << " edges\n";
        std::cout << "  Total insert time (us): " << us << " average per edge (us): " << avg_us << "\n";

        in.close();
    }

    // 调用 auxo 的 debugPrint，但不展示块细节
    auxo.debugPrint(true);
}

} // namespace pet
