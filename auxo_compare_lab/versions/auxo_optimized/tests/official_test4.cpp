#include "official_test4.h"

#include <fstream>
#include <iostream>
#include <string>
#include <optional>
#include <thread>
#include <vector>

#include "benchmark_config.h"

namespace pet {

namespace {
size_t choose_thread_count(size_t work_items) {
    if (work_items < 2048) {
        return 1;
    }

    size_t hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads == 0) {
        hardware_threads = 4;
    }
    hardware_threads = std::min<size_t>(hardware_threads, 8);
    return std::max<size_t>(1, std::min(hardware_threads, work_items));
}

template <typename Item, typename Fn>
static void parallel_for_items(const std::vector<Item>& items, Fn&& fn) {
    if (items.empty()) {
        return;
    }

    const size_t thread_count = choose_thread_count(items.size());
    if (thread_count <= 1) {
        for (const auto& item : items) {
            fn(item);
        }
        return;
    }

    std::vector<std::thread> workers;
    workers.reserve(thread_count);
    const size_t chunk_size = (items.size() + thread_count - 1) / thread_count;

    for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
        const size_t begin = thread_index * chunk_size;
        const size_t end = std::min(items.size(), begin + chunk_size);
        if (begin >= end) {
            break;
        }

        workers.emplace_back([&, begin, end]() {
            for (size_t index = begin; index < end; ++index) {
                fn(items[index]);
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }
}

template <typename Item, typename Fn>
static std::pair<size_t, size_t> parallel_found_correct(const std::vector<Item>& items, Fn&& fn) {
    if (items.empty()) {
        return {0, 0};
    }

    const size_t thread_count = choose_thread_count(items.size());
    if (thread_count <= 1) {
        size_t found = 0;
        size_t correct = 0;
        for (const auto& item : items) {
            auto result = fn(item);
            found += result.first ? 1 : 0;
            correct += result.second ? 1 : 0;
        }
        return {found, correct};
    }

    std::vector<std::thread> workers;
    workers.reserve(thread_count);
    std::vector<std::pair<size_t, size_t>> partial(thread_count, {0, 0});
    const size_t chunk_size = (items.size() + thread_count - 1) / thread_count;

    for (size_t thread_index = 0; thread_index < thread_count; ++thread_index) {
        const size_t begin = thread_index * chunk_size;
        const size_t end = std::min(items.size(), begin + chunk_size);
        if (begin >= end) {
            break;
        }

        workers.emplace_back([&, thread_index, begin, end]() {
            size_t found = 0;
            size_t correct = 0;
            for (size_t index = begin; index < end; ++index) {
                auto result = fn(items[index]);
                found += result.first ? 1 : 0;
                correct += result.second ? 1 : 0;
            }
            partial[thread_index] = {found, correct};
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    size_t found = 0;
    size_t correct = 0;
    for (const auto& item : partial) {
        found += item.first;
        correct += item.second;
    }
    return {found, correct};
}

struct EdgeQueryItem {
    int u = 0;
    int v = 0;
    uint64_t expected = 0;
};

struct NodeQueryItem {
    int node = 0;
    uint64_t expected = 0;
};
} // namespace

Test4::Test4() {}

static std::vector<EdgeQueryItem> load_edge_queries(const std::string& path) {
    std::vector<EdgeQueryItem> queries;
    std::ifstream in(path);
    if (!in) {
        return queries;
    }

    int u = 0;
    int v = 0;
    uint64_t w = 0;
    while (in >> u >> v >> w) {
        queries.push_back({u, v, w});
    }
    return queries;
}

static std::vector<NodeQueryItem> load_node_queries(const std::string& path) {
    std::vector<NodeQueryItem> queries;
    std::ifstream in(path);
    if (!in) {
        return queries;
    }

    int node = 0;
    uint64_t expected = 0;
    while (in >> node >> expected) {
        queries.push_back({node, expected});
    }
    return queries;
}

void Test4::solution() {
    using clock = std::chrono::steady_clock;
    const bool parallel_enabled = g_parallel_queries_enabled;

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

    auto edge_queries = load_edge_queries(files[1]);
    auto in_queries = load_node_queries(files[2]);
    auto out_queries = load_node_queries(files[3]);

    // 2. Edge queries: each line u v w, check that auxo.queryEdge(u,v) == w
    {
        size_t total = edge_queries.size();
        size_t found = 0;
        size_t correct = 0;

        auto t1 = clock::now();
        if (parallel_enabled) {
            std::tie(found, correct) = parallel_found_correct(edge_queries, [&](const EdgeQueryItem& query) {
                auto res = auxo.queryEdge(query.u, query.v);
                bool hit = res.has_value();
                bool matched = hit && (*res == query.expected);
                return std::make_pair(hit, matched);
            });
        } else {
            for (const auto& query : edge_queries) {
                auto res = auxo.queryEdge(query.u, query.v);
                bool hit = res.has_value();
                bool matched = hit && (*res == query.expected);
                found += hit ? 1 : 0;
                correct += matched ? 1 : 0;
            }
        }
        auto t2 = clock::now();

        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_us = total ? static_cast<double>(us) / total : 0.0;

        std::cout << "Edge queries from " << files[1] << ": total=" << total << " found=" << found << " correct=" << correct << "\n";
        std::cout << "  Total query time (us): " << us << " average per query (us): " << avg_us << "\n";
    }

    // 3. Node in-degree queries: each line v w, check auxo.queryInDegree(v) == w
    {
        size_t total = in_queries.size();
        size_t found = 0;
        size_t correct = 0;

        auto t1 = clock::now();
        if (parallel_enabled) {
            std::tie(found, correct) = parallel_found_correct(in_queries, [&](const NodeQueryItem& query) {
                auto res = auxo.queryInDegree(query.node);
                bool hit = res.has_value();
                bool matched = hit && (*res == query.expected);
                return std::make_pair(hit, matched);
            });
        } else {
            for (const auto& query : in_queries) {
                auto res = auxo.queryInDegree(query.node);
                bool hit = res.has_value();
                bool matched = hit && (*res == query.expected);
                found += hit ? 1 : 0;
                correct += matched ? 1 : 0;
            }
        }
        auto t2 = clock::now();

        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_us = total ? static_cast<double>(us) / total : 0.0;

        std::cout << "Node in-degree queries from " << files[2] << ": total=" << total << " found=" << found << " correct=" << correct << "\n";
        std::cout << "  Total query time (us): " << us << " average per query (us): " << avg_us << "\n";
    }

    // 4. Node out-degree queries: each line u w, check auxo.queryOutDegree(u) == w
    {
        size_t total = out_queries.size();
        size_t found = 0;
        size_t correct = 0;

        auto t1 = clock::now();
        if (parallel_enabled) {
            std::tie(found, correct) = parallel_found_correct(out_queries, [&](const NodeQueryItem& query) {
                auto res = auxo.queryOutDegree(query.node);
                bool hit = res.has_value();
                bool matched = hit && (*res == query.expected);
                return std::make_pair(hit, matched);
            });
        } else {
            for (const auto& query : out_queries) {
                auto res = auxo.queryOutDegree(query.node);
                bool hit = res.has_value();
                bool matched = hit && (*res == query.expected);
                found += hit ? 1 : 0;
                correct += matched ? 1 : 0;
            }
        }
        auto t2 = clock::now();

        auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_us = total ? static_cast<double>(us) / total : 0.0;

        std::cout << "Node out-degree queries from " << files[3] << ": total=" << total << " found=" << found << " correct=" << correct << "\n";
        std::cout << "  Total query time (us): " << us << " average per query (us): " << avg_us << "\n";
    }

    // Optional: print detailed structure
    auxo.debugPrint(false);
}

} // namespace pet
