#include "official_test2.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <map>
#include <tuple>

namespace pet {

Test2::Test2() {}

void Test2::solution() {
    // read edges and insert into auxo
    {
        std::string path = files[0];
        std::ifstream in(path);
        if (!in) {
            std::cerr << "Failed to open edges file: " << path << "\n";
            return;
        }
        int u, v;
        uint64_t w;
        while (in >> u >> v >> w) {
            auxo.insert(u, v, w);
        }
    }

    // parse truth answer file
    std::map<std::pair<int,int>, uint64_t> expected_edges;
    std::map<int, uint64_t> expected_out;
    std::map<int, uint64_t> expected_in;

    {
        std::string path = files[1];
        std::ifstream in(path);
        if (!in) {
            std::cerr << "Failed to open truth answer file: " << path << "\n";
            return;
        }

        std::string line;
        enum Section { NONE, EDGES, OUT, IN } section = NONE;
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            if (line.find("Edge Weights:") != std::string::npos) {
                section = EDGES;
                continue;
            }
            if (line.find("Out Degrees:") != std::string::npos) {
                section = OUT;
                continue;
            }
            if (line.find("In Degrees:") != std::string::npos) {
                section = IN;
                continue;
            }

            std::istringstream iss(line);
            if (section == EDGES) {
                int u, v;
                char eq;
                uint64_t w;
                // format: "u v = w"
                if (iss >> u >> v) {
                    // skip optional '=' token
                    if (iss >> eq) {
                        if (eq == '=') {
                            if (!(iss >> w)) continue;
                        } else {
                            // eq was not '='; try to parse w using remaining
                            iss.clear();
                            iss.str(line);
                            std::string tmp;
                            // find last token as number
                            std::vector<std::string> toks;
                            while (iss >> tmp) toks.push_back(tmp);
                            if (!toks.empty()) {
                                try {
                                    w = std::stoull(toks.back());
                                } catch (...) { continue; }
                            } else continue;
                        }
                        expected_edges[{u,v}] = w;
                    }
                }
            } else if (section == OUT || section == IN) {
                // format: "node : value" or "node :value" or "node:value"
                int node;
                char colon;
                uint64_t val;
                if (iss >> node) {
                    // skip optional ':' token
                    if (iss >> colon) {
                        if (colon == ':') {
                            if (!(iss >> val)) continue;
                        } else {
                            // maybe token was like ":"
                            iss.clear();
                            iss.str(line);
                            std::string tmp;
                            std::vector<std::string> toks;
                            while (iss >> tmp) toks.push_back(tmp);
                            if (toks.size() >= 3) {
                                try { val = std::stoull(toks.back()); }
                                catch (...) { continue; }
                            } else continue;
                        }
                    }

                    if (section == OUT) expected_out[node] = val;
                    else expected_in[node] = val;
                }
            }
        }
    }

    // check edge weights
    size_t total_edges = expected_edges.size();
    size_t mismatch_edges = 0;
    size_t report_limit = 10;

    for (const auto &kv : expected_edges) {
        int u = kv.first.first;
        int v = kv.first.second;
        uint64_t exp = kv.second;
        auto got = auxo.queryEdge(u, v);
        uint64_t gotv = got.value_or(0);
        if (gotv != exp) {
            ++mismatch_edges;
            if (report_limit > 0) {
                std::cout << "Edge mismatch: " << u << " " << v << " expected=" << exp << " got=" << gotv << "\n";
                --report_limit;
            }
        }
    }

    // check out degrees
    size_t total_out = expected_out.size();
    size_t mismatch_out = 0;
    report_limit = 10;
    for (const auto &kv : expected_out) {
        int node = kv.first;
        uint64_t exp = kv.second;
        auto got = auxo.queryOutDegree(node);
        uint64_t gotv = got.value_or(0);
        if (gotv != exp) {
            ++mismatch_out;
            if (report_limit > 0) {
                std::cout << "OutDegree mismatch: " << node << " expected=" << exp << " got=" << gotv << "\n";
                --report_limit;
            }
        }
    }

    // check in degrees
    size_t total_in = expected_in.size();
    size_t mismatch_in = 0;
    report_limit = 10;
    for (const auto &kv : expected_in) {
        int node = kv.first;
        uint64_t exp = kv.second;
        auto got = auxo.queryInDegree(node);
        uint64_t gotv = got.value_or(0);
        if (gotv != exp) {
            ++mismatch_in;
            if (report_limit > 0) {
                std::cout << "InDegree mismatch: " << node << " expected=" << exp << " got=" << gotv << "\n";
                --report_limit;
            }
        }
    }

    std::cout << "Edge checks: " << total_edges << " total, " << mismatch_edges << " mismatches\n";
    std::cout << "Out degree checks: " << total_out << " total, " << mismatch_out << " mismatches\n";
    std::cout << "In degree checks: " << total_in << " total, " << mismatch_in << " mismatches\n";

	auxo.debugPrint(true);
}

} // namespace pet
