#include "querysupportstruct.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include <string.h>
#include <utility>
#include <tuple>
#include <vector>

using namespace std;

namespace {
struct CompareConfig {
    string dataset = "../../data/lkml/rawdata.txt";
    string edge_query = "../../data/lkml/edgeQueryTest.txt";
    string node_in_query = "../../data/lkml/nodeInQueryTest.txt";
    string node_out_query = "../../data/lkml/nodeOutQueryTest.txt";
    string truth_edges = "../../data/lkml/truth_edges.txt";
    string truth_answer = "../../data/lkml/truth_answer.txt";
    string dataset_1e4 = "../../data/lkml/data_1e4.txt";
    string dataset_1e5 = "../../data/lkml/data_1e5.txt";
    string dataset_1e6 = "../../data/lkml/data_1e6.txt";
    string dataset_skew = "../../data/lkml/data_skew.txt";
    string result = "../result/lkml.txt";
    int fpl = 16;
    int cols = 4;
    int candi_num = 16;
    int width = 100;
    int test_id = 4;
};

static CompareConfig parseConfig(int argc, char* argv[]) {
    CompareConfig config;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-dataset") == 0 && i + 1 < argc) {
            config.dataset = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "-edge") == 0 && i + 1 < argc) {
            config.edge_query = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "-nodein") == 0 && i + 1 < argc) {
            config.node_in_query = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "-nodeout") == 0 && i + 1 < argc) {
            config.node_out_query = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "-result") == 0 && i + 1 < argc) {
            config.result = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "-truth_edges") == 0 && i + 1 < argc) {
            config.truth_edges = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "-truth_answer") == 0 && i + 1 < argc) {
            config.truth_answer = argv[++i];
            continue;
        }
        if (strcmp(argv[i], "--test") == 0 && i + 1 < argc) {
            config.test_id = atoi(argv[++i]);
            continue;
        }
        if (strcmp(argv[i], "-fpl") == 0 && i + 1 < argc) {
            config.fpl = atoi(argv[++i]);
            continue;
        }
        if (strcmp(argv[i], "-width") == 0 && i + 1 < argc) {
            config.width = atoi(argv[++i]);
            continue;
        }
        if (strcmp(argv[i], "-cols") == 0 && i + 1 < argc) {
            config.cols = atoi(argv[++i]);
            continue;
        }
        if (strcmp(argv[i], "-candiNum") == 0 && i + 1 < argc) {
            config.candi_num = atoi(argv[++i]);
            continue;
        }
    }
    return config;
}

static int run_compare_test2(const CompareConfig& config) {
    cout << "Compare mode Test2\n";
    cout << "The parameters are shown as below:\n"
         << "truth_edges: " << config.truth_edges
         << " truth_answer: " << config.truth_answer
         << " cols: " << config.cols
         << " candiNum: " << config.candi_num
         << " fpl: " << config.fpl
         << " width: " << config.width << endl;

    Auxo* auxo = new Auxo(config.width, config.cols, config.candi_num, config.fpl);
    ifstream edges_in(config.truth_edges);
    if (!edges_in.is_open()) {
        cout << "Error in open file, Path = " << config.truth_edges << endl;
        delete auxo;
        return -1;
    }

    using clock = chrono::steady_clock;
    int u = 0;
    int v = 0;
    unsigned int w = 0;
    size_t edge_count = 0;
    auto insert_begin = clock::now();
    while (edges_in >> u >> v >> w) {
        double dummy_insert_time = 0.0;
        auxo->insert(to_string(u), to_string(v), w, dummy_insert_time);
        ++edge_count;
    }
    auto insert_end = clock::now();
    auto insert_us = chrono::duration_cast<chrono::microseconds>(insert_end - insert_begin).count();
    double avg_insert = edge_count == 0 ? 0.0 : static_cast<double>(insert_us) / static_cast<double>(edge_count);

    map<pair<int, int>, unsigned long long> expected_edges;
    map<int, unsigned long long> expected_out;
    map<int, unsigned long long> expected_in;

    {
        ifstream truth_in(config.truth_answer);
        if (!truth_in.is_open()) {
            cout << "Error in open file, Path = " << config.truth_answer << endl;
            delete auxo;
            return -1;
        }

        string line;
        enum Section { NONE, EDGES, OUT, IN } section = NONE;
        while (getline(truth_in, line)) {
            if (line.empty()) {
                continue;
            }
            if (line.find("Edge Weights:") != string::npos) {
                section = EDGES;
                continue;
            }
            if (line.find("Out Degrees:") != string::npos) {
                section = OUT;
                continue;
            }
            if (line.find("In Degrees:") != string::npos) {
                section = IN;
                continue;
            }

            istringstream iss(line);
            if (section == EDGES) {
                int edge_u = 0;
                int edge_v = 0;
                char eq = 0;
                unsigned long long expected = 0;
                if (iss >> edge_u >> edge_v) {
                    if (iss >> eq) {
                        if (eq == '=') {
                            if (!(iss >> expected)) {
                                continue;
                            }
                        } else {
                            iss.clear();
                            iss.str(line);
                            string token;
                            vector<string> tokens;
                            while (iss >> token) {
                                tokens.push_back(token);
                            }
                            if (tokens.empty()) {
                                continue;
                            }
                            try {
                                expected = stoull(tokens.back());
                            } catch (...) {
                                continue;
                            }
                        }
                        expected_edges[{edge_u, edge_v}] = expected;
                    }
                }
            } else if (section == OUT || section == IN) {
                int node = 0;
                char colon = 0;
                unsigned long long expected = 0;
                if (iss >> node) {
                    if (iss >> colon) {
                        if (colon == ':') {
                            if (!(iss >> expected)) {
                                continue;
                            }
                        } else {
                            iss.clear();
                            iss.str(line);
                            string token;
                            vector<string> tokens;
                            while (iss >> token) {
                                tokens.push_back(token);
                            }
                            if (tokens.empty()) {
                                continue;
                            }
                            try {
                                expected = stoull(tokens.back());
                            } catch (...) {
                                continue;
                            }
                        }
                    }

                    if (section == OUT) {
                        expected_out[node] = expected;
                    } else {
                        expected_in[node] = expected;
                    }
                }
            }
        }
    }

    size_t edge_total = expected_edges.size();
    size_t edge_correct = 0;
    for (const auto& kv : expected_edges) {
        double dummy_query_time = 0.0;
        int res = auxo->edgeQuery(to_string(kv.first.first), to_string(kv.first.second), dummy_query_time);
        if (static_cast<unsigned long long>(res) == kv.second) {
            ++edge_correct;
        }
    }

    size_t out_total = expected_out.size();
    size_t out_correct = 0;
    for (const auto& kv : expected_out) {
        double dummy_query_time = 0.0;
        int res = auxo->nodeValueQuery(to_string(kv.first), 0, dummy_query_time);
        if (static_cast<unsigned long long>(res) == kv.second) {
            ++out_correct;
        }
    }

    size_t in_total = expected_in.size();
    size_t in_correct = 0;
    for (const auto& kv : expected_in) {
        double dummy_query_time = 0.0;
        int res = auxo->nodeValueQuery(to_string(kv.first), 1, dummy_query_time);
        if (static_cast<unsigned long long>(res) == kv.second) {
            ++in_correct;
        }
    }

    cout << "Edge checks: " << edge_total << " total, " << (edge_total - edge_correct) << " mismatches\n";
    cout << "Out degree checks: " << out_total << " total, " << (out_total - out_correct) << " mismatches\n";
    cout << "In degree checks: " << in_total << " total, " << (in_total - in_correct) << " mismatches\n";

    cout << "Auxo compare summary:\n";
    cout << "  Loaded edges: " << edge_count << endl;
    cout << "  Avg insert time (us): " << avg_insert << endl;
    cout << "  Fingerprint memory (M): " << static_cast<double>(auxo->memoryAllocated2) / 131072.0 << endl;
    cout << "  Estimated total memory (M): " << static_cast<double>(auxo->memoryAllocated1 + auxo->memoryAllocated2 + auxo->memoryAllocated3) / 131072.0 << endl;

    delete auxo;
    return 0;
}

template <typename QueryFn>
static pair<size_t, size_t> run_edge_query_file(Auxo* auxo, const string& path, QueryFn&& query_fn, double& total_us) {
    ifstream input(path);
    if (!input.is_open()) {
        cout << "Error in open file, Path = " << path << endl;
        return {0, 0};
    }
    using clock = chrono::steady_clock;
    int64_t u = 0;
    int64_t v = 0;
    int expected = 0;
    size_t total = 0;
    size_t correct = 0;
    auto begin = clock::now();
    while (input >> u >> v >> expected) {
        ++total;
        int result = query_fn(auxo, to_string(u), to_string(v));
        if (result == expected) {
            ++correct;
        }
    }
    auto end = clock::now();
    total_us = static_cast<double>(chrono::duration_cast<chrono::microseconds>(end - begin).count());
    return {total, correct};
}

template <typename QueryFn>
static pair<size_t, size_t> run_node_query_file(Auxo* auxo, const string& path, int type, QueryFn&& query_fn, double& total_us) {
    ifstream input(path);
    if (!input.is_open()) {
        cout << "Error in open file, Path = " << path << endl;
        return {0, 0};
    }
    using clock = chrono::steady_clock;
    int node = 0;
    int expected = 0;
    size_t total = 0;
    size_t correct = 0;
    auto begin = clock::now();
    while (input >> node >> expected) {
        ++total;
        int result = query_fn(auxo, to_string(node), type);
        if (result == expected) {
            ++correct;
        }
    }
    auto end = clock::now();
    total_us = static_cast<double>(chrono::duration_cast<chrono::microseconds>(end - begin).count());
    return {total, correct};
}

static int run_compare_test1(const CompareConfig& config) {
    cout << "Compare mode Test1\n";
    const vector<string> files = {
        config.dataset_1e4,
        config.dataset_1e5,
        config.dataset_1e6,
        config.dataset_skew
    };
    for (const auto& path : files) {
        ifstream in(path);
        if (!in.is_open()) {
            cout << "Failed to open file: " << path << "\n";
            continue;
        }

        vector<tuple<int64_t, int64_t, int>> edges;
        edges.reserve(100000);
        int64_t u = 0;
        int64_t v = 0;
        int w = 0;
        while (in >> u >> v >> w) {
            edges.emplace_back(u, v, w);
        }
        if (edges.empty()) {
            cout << "File " << path << " contains no edges.\n";
            continue;
        }

        Auxo* auxo = new Auxo(config.width, config.cols, config.candi_num, config.fpl);
        using clock = chrono::steady_clock;
        auto insert_begin = clock::now();
        for (const auto& edge : edges) {
            double dummy = 0.0;
            auxo->insert(to_string(get<0>(edge)), to_string(get<1>(edge)), get<2>(edge), dummy);
        }
        auto insert_end = clock::now();
        auto insert_us = chrono::duration_cast<chrono::microseconds>(insert_end - insert_begin).count();
        double avg_insert = static_cast<double>(insert_us) / static_cast<double>(edges.size());

        auto edge_query_begin = clock::now();
        for (const auto& edge : edges) {
            double dummy = 0.0;
            (void)auxo->edgeQuery(to_string(get<0>(edge)), to_string(get<1>(edge)), dummy);
        }
        auto edge_query_end = clock::now();
        auto edge_query_us = chrono::duration_cast<chrono::microseconds>(edge_query_end - edge_query_begin).count();
        double avg_edge_query = static_cast<double>(edge_query_us) / static_cast<double>(edges.size());

        vector<int64_t> nodes;
        nodes.reserve(edges.size() * 2);
        for (const auto& edge : edges) {
            nodes.push_back(get<0>(edge));
            nodes.push_back(get<1>(edge));
        }
        sort(nodes.begin(), nodes.end());
        nodes.erase(unique(nodes.begin(), nodes.end()), nodes.end());
        size_t sample_k = max<size_t>(1, nodes.size() / 100);
        mt19937 gen(2026);
        shuffle(nodes.begin(), nodes.end(), gen);
        vector<int64_t> sample_nodes(nodes.begin(), nodes.begin() + min(sample_k, nodes.size()));

        auto in_begin = clock::now();
        for (auto node : sample_nodes) {
            double dummy = 0.0;
            (void)auxo->nodeValueQuery(to_string(node), 1, dummy);
        }
        auto in_end = clock::now();
        auto in_us = chrono::duration_cast<chrono::microseconds>(in_end - in_begin).count();
        double avg_in = static_cast<double>(in_us) / static_cast<double>(sample_nodes.size());

        auto out_begin = clock::now();
        for (auto node : sample_nodes) {
            double dummy = 0.0;
            (void)auxo->nodeValueQuery(to_string(node), 0, dummy);
        }
        auto out_end = clock::now();
        auto out_us = chrono::duration_cast<chrono::microseconds>(out_end - out_begin).count();
        double avg_out = static_cast<double>(out_us) / static_cast<double>(sample_nodes.size());

        cout << "File: " << path << "\n";
        cout << "  Edges: " << edges.size() << "\n";
        cout << "  Avg insert time (us): " << avg_insert << "\n";
        cout << "  Avg edge query time (us): " << avg_edge_query << "\n";
        cout << "  Sampled nodes (" << sample_nodes.size() << ") for degree queries\n";
        cout << "  Avg indegree query time (us): " << avg_in << "\n";
        cout << "  Avg outdegree query time (us): " << avg_out << "\n";

        delete auxo;
    }
    return 0;
}

static int run_compare_test3(const CompareConfig& config) {
    cout << "Compare mode Test3\n";
    const string path = config.dataset_1e5;
    ifstream in(path);
    if (!in.is_open()) {
        cout << "Failed to open file: " << path << "\n";
        return -1;
    }

    Auxo* auxo = new Auxo(config.width, config.cols, config.candi_num, config.fpl);
    using clock = chrono::steady_clock;
    int u = 0;
    int v = 0;
    int w = 0;
    size_t count = 0;
    auto begin = clock::now();
    while (in >> u >> v >> w) {
        double dummy = 0.0;
        auxo->insert(to_string(u), to_string(v), w, dummy);
        ++count;
    }
    auto end = clock::now();
    auto us = chrono::duration_cast<chrono::microseconds>(end - begin).count();
    double avg_us = count == 0 ? 0.0 : static_cast<double>(us) / static_cast<double>(count);
    cout << "File: " << path << " - Inserted " << count << " edges\n";
    cout << "  Total insert time (us): " << us << " average per edge (us): " << avg_us << "\n";
    cout << "Auxo compare summary:\n";
    cout << "  Fingerprint memory (M): " << static_cast<double>(auxo->memoryAllocated2) / 131072.0 << "\n";
    cout << "  Estimated total memory (M): " << static_cast<double>(auxo->memoryAllocated1 + auxo->memoryAllocated2 + auxo->memoryAllocated3) / 131072.0 << "\n";
    delete auxo;
    return 0;
}

static int run_compare_test4(const CompareConfig& config) {
    cout << "Compare mode Test4\n";
    cout << "The parameters are shown as below:\n"
         << "dataset: " << config.dataset
         << " edge: " << config.edge_query
         << " nodeIn: " << config.node_in_query
         << " nodeOut: " << config.node_out_query
         << " result: " << config.result
         << " cols: " << config.cols
         << " candiNum: " << config.candi_num
         << " fpl: " << config.fpl
         << " width: " << config.width << endl;

    Auxo* auxo = new Auxo(config.width, config.cols, config.candi_num, config.fpl);
    ifstream in(config.dataset);
    if (!in.is_open()) {
        cout << "Error in open file, Path = " << config.dataset << endl;
        delete auxo;
        return -1;
    }

    using clock = chrono::steady_clock;
    int64_t s = 0;
    int64_t d = 0;
    int w = 0;
    unsigned int t = 0;
    size_t edge_count = 0;
    auto insert_begin = clock::now();
    while (in >> s >> d >> w >> t) {
        double dummy_insert_time = 0.0;
        auxo->insert(to_string(s), to_string(d), w, dummy_insert_time);
        ++edge_count;
    }
    auto insert_end = clock::now();
    auto insert_us = chrono::duration_cast<chrono::microseconds>(insert_end - insert_begin).count();
    double avg_insert = edge_count == 0 ? 0.0 : static_cast<double>(insert_us) / static_cast<double>(edge_count);

    size_t edge_total = 0;
    size_t edge_correct = 0;
    {
        ifstream edge_in(config.edge_query);
        if (!edge_in.is_open()) {
            cout << "Error in open file, Path = " << config.edge_query << endl;
            delete auxo;
            return -1;
        }
        int64_t edge_u = 0;
        int64_t edge_v = 0;
        int edge_w = 0;
        auto query_begin = clock::now();
        while (edge_in >> edge_u >> edge_v >> edge_w) {
            ++edge_total;
            double dummy_query_time = 0.0;
            int res = auxo->edgeQuery(to_string(edge_u), to_string(edge_v), dummy_query_time);
            if (res == edge_w) {
                ++edge_correct;
            }
        }
        auto query_end = clock::now();
        auto query_us = chrono::duration_cast<chrono::microseconds>(query_end - query_begin).count();
        double avg_query = edge_total == 0 ? 0.0 : static_cast<double>(query_us) / static_cast<double>(edge_total);

        cout << "Edge queries from " << config.edge_query
             << ": total=" << edge_total
             << " found=" << edge_total
             << " correct=" << edge_correct << endl;
        cout << "  Total query time (us): " << query_us
             << " average per query (us): " << avg_query << endl;
    }

    {
        ifstream node_in(config.node_in_query);
        if (!node_in.is_open()) {
            cout << "Error in open file, Path = " << config.node_in_query << endl;
            delete auxo;
            return -1;
        }
        int v = 0;
        int w_expected = 0;
        auto query_begin = clock::now();
        size_t total = 0;
        size_t correct = 0;
        while (node_in >> v >> w_expected) {
            ++total;
            double dummy_query_time = 0.0;
            int res = auxo->nodeValueQuery(to_string(v), 1, dummy_query_time);
            if (res == w_expected) {
                ++correct;
            }
        }
        auto query_end = clock::now();
        auto query_us = chrono::duration_cast<chrono::microseconds>(query_end - query_begin).count();
        double avg_query = total == 0 ? 0.0 : static_cast<double>(query_us) / static_cast<double>(total);

        cout << "Node in-degree queries from " << config.node_in_query
             << ": total=" << total
             << " found=" << total
             << " correct=" << correct << endl;
        cout << "  Total query time (us): " << query_us
             << " average per query (us): " << avg_query << endl;
    }

    {
        ifstream node_out(config.node_out_query);
        if (!node_out.is_open()) {
            cout << "Error in open file, Path = " << config.node_out_query << endl;
            delete auxo;
            return -1;
        }
        int u = 0;
        int w_expected = 0;
        auto query_begin = clock::now();
        size_t total = 0;
        size_t correct = 0;
        while (node_out >> u >> w_expected) {
            ++total;
            double dummy_query_time = 0.0;
            int res = auxo->nodeValueQuery(to_string(u), 0, dummy_query_time);
            if (res == w_expected) {
                ++correct;
            }
        }
        auto query_end = clock::now();
        auto query_us = chrono::duration_cast<chrono::microseconds>(query_end - query_begin).count();
        double avg_query = total == 0 ? 0.0 : static_cast<double>(query_us) / static_cast<double>(total);

        cout << "Node out-degree queries from " << config.node_out_query
             << ": total=" << total
             << " found=" << total
             << " correct=" << correct << endl;
        cout << "  Total query time (us): " << query_us
             << " average per query (us): " << avg_query << endl;
    }

    cout << "Auxo compare summary:\n";
    cout << "  Loaded edges: " << edge_count << endl;
    cout << "  Avg insert time (us): " << avg_insert << endl;
    cout << "  Fingerprint memory (M): " << static_cast<double>(auxo->memoryAllocated2) / 131072.0 << endl;
    cout << "  Estimated total memory (M): " << static_cast<double>(auxo->memoryAllocated1 + auxo->memoryAllocated2 + auxo->memoryAllocated3) / 131072.0 << endl;

    delete auxo;
    return 0;
}

static int run_compare_benchmark(const CompareConfig& config) {
    cout << "The parameters are shown as below:\n"
         << "test: " << config.test_id
         << " width: " << config.width
         << " cols: " << config.cols
         << " candiNum: " << config.candi_num
         << " fpl: " << config.fpl << endl;

    if (config.test_id == 2) {
        return run_compare_test2(config);
    }
    if (config.test_id == 1) {
        return run_compare_test1(config);
    }
    if (config.test_id == 3) {
        return run_compare_test3(config);
    }
    return run_compare_test4(config);
}
} // namespace

int main(int argc, char* argv[])
{
    bool compare_mode = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--compare") == 0) {
            compare_mode = true;
            break;
        }
    }

    if (compare_mode) {
        CompareConfig config = parseConfig(argc, argv);
        return run_compare_benchmark(config);
    }

    string dataset="../../data/lkml/rawdata.txt";
    string nodeOut="../../data/lkml/nodeOutQueryTest.txt";
    string nodeIn="../../data/lkml/nodeInQueryTest.txt";
    string edge="../../data/lkml/edgeQueryTest.txt";
    string result="../result/lkml.txt";

    int fpl=16,cols=4,candiNum=16,width=100;

    for (int i = 0; i < argc; i++) {
		if (strcmp(argv[i], "-dataset") == 0) {
			dataset = argv[++i];
		}
		if (strcmp(argv[i], "-result") == 0) {
			result = argv[++i];
		}
		if (strcmp(argv[i], "-fpl") == 0) {
			fpl = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-width") == 0) {
			width = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-cols") == 0) {
			cols = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-candiNum") == 0) {
			candiNum = atoi(argv[++i]);
		}
    }
    cout<<"The parameters are shown as below:\n"<<"dataset: "<<dataset<<" result: "<<result<<" cols: "<<cols<<" candiNum: "<<candiNum<<" fpl: "<<fpl<<endl;

    Auxo *auxo=new Auxo(width,cols,candiNum,fpl);//side width of the matrix, length of the hash address, number of the candidate bucket, length of the fingerprint
    AuxoPro *auxopro=new AuxoPro(width,cols,candiNum,fpl);
    GSS_Chain *gsschain=new GSS_Chain(width,cols,candiNum,fpl);
    int num=0;

    ofstream out1(result);

    ifstream ifs;
    ifs.open(dataset);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << dataset << endl;
		return -1;
	}

	int64_t s, d;
    int w;
    unsigned int t;
    double AuxoMatrixTime=0,
           ComMatrixTime=0,
           GSSMatrixTime=0;
    cout<<"Insertion starts\n";
    while(!ifs.eof())
    {
	    ifs >> s >> d >> w >> t;

	    auxo->insert(to_string(s), to_string(d),w,AuxoMatrixTime);
	    auxopro->insert(to_string(s), to_string(d),w,ComMatrixTime);
	    gsschain->insert(to_string(s), to_string(d),w,GSSMatrixTime);
	    num++;
    }
    out1<<"The over all throughput of Auxo: "<<num/(AuxoMatrixTime/1e6)<<"/s\n";
    out1<<"The over all throughput of proportional Auxo: "<<num/(ComMatrixTime/1e6)<<"/s\n";
    out1<<"The over all throughput of GSS_Chain: "<<num/(GSSMatrixTime/1e6)<<"/s\n";
    out1<<"\n-----------------------------------------------------------------------------------\n\n";
    out1<<"The consumed memory of fingerprints for Auxo: "<<(double)(auxo->memoryAllocated2)/131072<<" M\n";
    out1<<"The consumed memory of fingerprints for proportional Auxo: "<<(double)(auxopro->memoryAllocated2)/131072<<" M\n";
    out1<<"The consumed memory of fingerprints for GSS_Chain: "<<(double)(gsschain->memoryAllocated2)/131072<<" M\n";
    return 0;
}
