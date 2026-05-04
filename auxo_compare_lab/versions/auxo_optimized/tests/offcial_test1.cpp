#include "official_test1.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <tuple>
#include <random>
#include <unordered_set>
#include <algorithm>
#include <thread>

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
} // namespace

Test1::Test1() {}

void Test1::solution() {
    const bool parallel_enabled = g_parallel_queries_enabled;
    for (const auto &fname : files) {
        std::string path = fname; // assume files are in working directory or provide full path
        std::ifstream in(path);
        if (!in) {
            std::cerr << "Failed to open file: " << path << "\n";
            continue;
        }

        std::vector<std::tuple<int,int,uint64_t>> edges;
        edges.reserve(100000);
        int u, v;
        uint64_t w;
        while (in >> u >> v >> w) {
            edges.emplace_back(u, v, w);
        }
        in.close();

        if (edges.empty()) {
            std::cout << "File " << path << " contains no edges.\n";
            continue;
        }

        // insertion benchmark
        Auxo<int> local_auxo;
        using clock = std::chrono::steady_clock;

        auto t1 = clock::now();
        for (const auto &e : edges) {

            local_auxo.insert(std::get<0>(e), std::get<1>(e), std::get<2>(e));

        }
        auto t2 = clock::now();
        auto insert_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_insert = static_cast<double>(insert_us) / edges.size();

        // edge query benchmark
        t1 = clock::now();
        if (parallel_enabled) {
            parallel_for_items(edges, [&](const auto& e) {
                (void)local_auxo.queryEdge(std::get<0>(e), std::get<1>(e));
            });
        } else {
            for (const auto& e : edges) {
                (void)local_auxo.queryEdge(std::get<0>(e), std::get<1>(e));
            }
        }
        t2 = clock::now();
        auto query_edge_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_query_edge = static_cast<double>(query_edge_us) / edges.size();

        // collect unique nodes
        std::vector<int> nodes;
        nodes.reserve(edges.size()*2);
        for (const auto &e : edges) {
            nodes.push_back(std::get<0>(e));
            nodes.push_back(std::get<1>(e));
        }
        std::sort(nodes.begin(), nodes.end());
        nodes.erase(std::unique(nodes.begin(), nodes.end()), nodes.end());

        size_t sample_k = std::max<size_t>(1, nodes.size() / 100); // 1%
        std::random_device rd;
        std::mt19937 gen(rd());
        std::shuffle(nodes.begin(), nodes.end(), gen);
        std::vector<int> sample_nodes(nodes.begin(), nodes.begin() + std::min(sample_k, nodes.size()));

        // indegree benchmark
        t1 = clock::now();
        if (parallel_enabled) {
            parallel_for_items(sample_nodes, [&](int node) {
                (void)local_auxo.queryInDegree(node);
            });
        } else {
            for (int node : sample_nodes) {
                (void)local_auxo.queryInDegree(node);
            }
        }
        t2 = clock::now();
        auto indeg_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_indeg = static_cast<double>(indeg_us) / sample_nodes.size();

        // outdegree benchmark
        t1 = clock::now();
        if (parallel_enabled) {
            parallel_for_items(sample_nodes, [&](int node) {
                (void)local_auxo.queryOutDegree(node);
            });
        } else {
            for (int node : sample_nodes) {
                (void)local_auxo.queryOutDegree(node);
            }
        }
        t2 = clock::now();
        auto outdeg_us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
        double avg_outdeg = static_cast<double>(outdeg_us) / sample_nodes.size();

        // print results
        std::cout << "File: " << path << "\n";
        std::cout << "  Edges: " << edges.size() << "\n";
        std::cout << "  Avg insert time (us): " << avg_insert << "\n";
        std::cout << "  Avg edge query time (us): " << avg_query_edge << "\n";
        std::cout << "  Sampled nodes (" << sample_nodes.size() << ") for degree queries\n";
        std::cout << "  Avg indegree query time (us): " << avg_indeg << "\n";
        std::cout << "  Avg outdegree query time (us): " << avg_outdeg << "\n";
        std::cout << std::flush;
    }
}

} // namespace pet
