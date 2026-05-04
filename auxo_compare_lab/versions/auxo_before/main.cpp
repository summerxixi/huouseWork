#include <iostream>
#include <filesystem>
#include <string>

#include "auxo.h"
#include "tests/official_test1.h"
#include "tests/official_test3.h"
#include "tests/official_test4.h"

int main(int argc, char** argv) {
	auto ensure_test_data_cwd = []() {
		if (!std::filesystem::exists("datas/data_1e4.txt") &&
			std::filesystem::exists("../datas/data_1e4.txt")) {
			std::filesystem::current_path("..");
		}
	};

	// Parameterized test entry:
	//   --test 1 : run Test1 performance suite
	//   --test 3 : run Test3 insertion/memory suite
	//   --test 4 : run Test4 with real dataset and query files
	for (int i = 1; i < argc; ++i) {
		std::string arg = argv[i];
		if (arg == "--test") {
			if (i + 1 >= argc) {
				std::cerr << "Missing value for --test. Supported: 1, 3, 4\n";
				return 1;
			}

			std::string test_id = argv[++i];
			if (test_id == "1") {
				ensure_test_data_cwd();
				pet::Test1 t;
				t.solution();
				return 0;
			}
			if (test_id == "3") {
				ensure_test_data_cwd();
				pet::Test3 t;
				t.solution();
				return 0;
			}
			if (test_id == "4") {
				ensure_test_data_cwd();
				pet::Test4 t;
				t.solution();
				return 0;
			}

			std::cerr << "Unsupported --test value: " << test_id << ". Supported: 1, 3, 4\n";
			return 1;
		}
		if (arg == "--help" || arg == "-h") {
			std::cout << "Usage:\n"
				<< "  ./pet2_main                 Run default demo\n"
				<< "  ./pet2_main --test 1        Run Test1 performance suite\n"
				<< "  ./pet2_main --test 3        Run Test3 insertion/memory suite\n"
				<< "  ./pet2_main --test 4        Run Test4 real dataset/query suite\n";
			return 0;
		}
	}

	using namespace pet;

	Auxo<std::string> auxo_graph;
	auxo_graph.insert("node1", "node2", 3);
	auxo_graph.insert("node2", "node3", 7);
	auxo_graph.insert("node1", "node3", 11);
	auxo_graph.insert("node1", "node3", 13);

	auto edge_weight = auxo_graph.queryEdge("node1", "node3");
	auto in_degree = auxo_graph.queryInDegree("node3");
	if (edge_weight.has_value()) {
		std::cout << "Edge weight from node1 to node3: " << edge_weight.value() << std::endl;
	} else {
		std::cout << "Edge from node1 to node3 not found." << std::endl;
	}
	if(in_degree.has_value()) {
		std::cout << "In-degree of node3: " << in_degree.value() << std::endl;
	} else {
		std::cout << "In-degree of node3 not found." << std::endl;
	}

	return 0;
}