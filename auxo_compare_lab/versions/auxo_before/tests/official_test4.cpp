#include "official_test4.h"

#include <fstream>
#include <iostream>
#include <string>
#include <optional>

namespace pet {

Test4::Test4() {}

void Test4::solution() {
    using clock = std::chrono::steady_clock;

    // 1. Load rawdata.txt which has lines: u v w t (we ignore t)
    {
        std::ifstream in(files[0]);
        if (!in) {
            std::cerr << "Failed to open file: " << files[0] << "\n";
        } else {
            int u, v;
            uint64_t w;
            long long t_ignore;
            size_t count = 0;

            auto t1 = clock::now();
            while (in >> u >> v >> w >> t_ignore) {
                auxo.insert(u, v, w);
                ++count;
            }
            auto t2 = clock::now();

            auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
            double avg_us = count ? static_cast<double>(us) / count : 0.0;

            std::cout << "Loaded " << count << " edges from " << files[0] << "\n";
            std::cout << "  Total insert time (us): " << us << " average per edge (us): " << avg_us << "\n";

            in.close();
        }
    }

    // 2. Edge queries: each line u v w, check that auxo.queryEdge(u,v) == w
    {
        std::ifstream in(files[1]);
        if (!in) {
            std::cerr << "Failed to open file: " << files[1] << "\n";
        } else {
            int u, v;
            uint64_t w;
            size_t total = 0;
            size_t found = 0;
            size_t correct = 0;

            auto t1 = clock::now();
            while (in >> u >> v >> w) {
                ++total;
                auto res = auxo.queryEdge(u, v);
                if (res) {
                    ++found;
                    if (*res == w) ++correct;
                }
            }
            auto t2 = clock::now();

            auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
            double avg_us = total ? static_cast<double>(us) / total : 0.0;

            std::cout << "Edge queries from " << files[1] << ": total=" << total << " found=" << found << " correct=" << correct << "\n";
            std::cout << "  Total query time (us): " << us << " average per query (us): " << avg_us << "\n";

            in.close();
        }
    }

    // 3. Node in-degree queries: each line v w, check auxo.queryInDegree(v) == w
    {
        std::ifstream in(files[2]);
        if (!in) {
            std::cerr << "Failed to open file: " << files[2] << "\n";
        } else {
            int v;
            uint64_t w;
            size_t total = 0;
            size_t found = 0;
            size_t correct = 0;

            auto t1 = clock::now();
            while (in >> v >> w) {
                ++total;
                auto res = auxo.queryInDegree(v);
                if (res) {
                    ++found;
                    if (*res == w) ++correct;
                }
            }
            auto t2 = clock::now();

            auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
            double avg_us = total ? static_cast<double>(us) / total : 0.0;

            std::cout << "Node in-degree queries from " << files[2] << ": total=" << total << " found=" << found << " correct=" << correct << "\n";
            std::cout << "  Total query time (us): " << us << " average per query (us): " << avg_us << "\n";

            in.close();
        }
    }

    // 4. Node out-degree queries: each line u w, check auxo.queryOutDegree(u) == w
    {
        std::ifstream in(files[3]);
        if (!in) {
            std::cerr << "Failed to open file: " << files[3] << "\n";
        } else {
            int u;
            uint64_t w;
            size_t total = 0;
            size_t found = 0;
            size_t correct = 0;

            auto t1 = clock::now();
            while (in >> u >> w) {
                ++total;
                auto res = auxo.queryOutDegree(u);
                if (res) {
                    ++found;
                    if (*res == w) ++correct;
                }
            }
            auto t2 = clock::now();

            auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
            double avg_us = total ? static_cast<double>(us) / total : 0.0;

            std::cout << "Node out-degree queries from " << files[3] << ": total=" << total << " found=" << found << " correct=" << correct << "\n";
            std::cout << "  Total query time (us): " << us << " average per query (us): " << avg_us << "\n";

            in.close();
        }
    }

    // Optional: print detailed structure
    auxo.debugPrint(false);
}

} // namespace pet
