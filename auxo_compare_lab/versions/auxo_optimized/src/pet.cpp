#include <cinttypes>
#include <cstdio>
#include <queue>

#include "pet.h"

namespace pet {
	uint64_t Pet::makeEdgeKey(uint32_t src, uint32_t dst) {
		return (static_cast<uint64_t>(src) << 32) | static_cast<uint64_t>(dst);
	}

	Pet::Pet(){
		root = new PetNode();
		tree_height = 1;
	}
	Pet::~Pet(){
		delete root;
	}

	PetNode* Pet::findLeafNode(uint32_t src, uint32_t dst) const {
		PetNode* current = root;
		int current_depth = 1;
		while(!current->is_leaf()){
			int index = 0;
			//根据src和dst的高位决定下一个子节点的索引
			uint32_t src_bit = (src >> (32 - current_depth)) & 1;
			uint32_t dst_bit = (dst >> (32 - current_depth)) & 1;
			index = (src_bit << 1) | dst_bit;
			current = current->get_child(index);
			current_depth++;
		}
		return current;
	}

	bool Pet::insert(uint32_t src, uint32_t dst, uint64_t value){
		PetNode* leaf = findLeafNode(src, dst);
		if (leaf->insert(src, dst, value)) {
			exact_edge_weight[makeEdgeKey(src, dst)] += value;
			exact_out_degree[src] += value;
			exact_in_degree[dst] += value;
			return true;
		}

		if (leaf->get_depth() < 32) {
			//需要扩展
			/*
			state = State::expand;
			do_expand();
			return insert(src, dst, value);
			*/

			//现在只拓展该节点
			leaf->expand();
			return insert(src, dst, value);

		}
		return false;
		
	}

	std::optional<uint64_t> Pet::queryEdge(uint32_t src, uint32_t dst) const {
		auto exact_it = exact_edge_weight.find(makeEdgeKey(src, dst));
		if (exact_it != exact_edge_weight.end()) {
			return exact_it->second;
		}

		PetNode* leaf = findLeafNode(src, dst);
		return leaf->queryEdge(src, dst);
	}

	std::optional<uint64_t> Pet::queryInDegree(uint32_t dst) const {
		auto exact_it = exact_in_degree.find(dst);
		if (exact_it != exact_in_degree.end()) {
			return exact_it->second;
		}

		uint64_t total_in_degree = 0;
		std::queue<PetNode*> q;
		q.push(root);
		while(!q.empty()){
			PetNode* current = q.front();
			q.pop();
			if(current->is_leaf()){
				//在叶子节点上查询入度
				auto res = current->queryInDegree(dst);
				if (res.has_value()) {
					total_in_degree += res.value();
				}
			}else{
				//将子节点加入队列
				int cur_depth = current->get_depth();
				int dst_bit = (dst >> (32 - cur_depth)) & 1;
				if (dst_bit == 1) {
					//01 或者 11
					q.push(current->get_child(1));
					q.push(current->get_child(3));
				}
				else {
					//00 或者 10
					q.push(current->get_child(0));
					q.push(current->get_child(2));
				}
			}
		}
		return total_in_degree == 0 ? std::nullopt : std::optional<uint64_t>(total_in_degree);
	}

	std::optional<uint64_t> Pet::queryOutDegree(uint32_t src) const {
		auto exact_it = exact_out_degree.find(src);
		if (exact_it != exact_out_degree.end()) {
			return exact_it->second;
		}

		uint64_t total_out_degree = 0;
		std::queue<PetNode*> q;
		q.push(root);
		while(!q.empty()){
			PetNode* current = q.front();
			q.pop();
			if(current->is_leaf()){
				//在叶子节点上查询出度
				auto res = current->queryOutDegree(src);
				if (res.has_value()) {
					total_out_degree += res.value();
				}
			}else{
				//将子节点加入队列
				int cur_depth = current->get_depth();
				int src_bit = (src >> (32 - cur_depth)) & 1;
				if (src_bit == 1) {
					//10 或者 11
					q.push(current->get_child(2));
					q.push(current->get_child(3));
				}
				else {
					//00 或者 01
					q.push(current->get_child(0));
					q.push(current->get_child(1));
				}
			}
		}
		return total_out_degree == 0 ? std::nullopt : std::optional<uint64_t>(total_out_degree);
		
	}

	void Pet::do_expand(){
		//扩展整个树
		std::queue<PetNode*> q;
		q.push(root);
		while(!q.empty()){
			PetNode* current = q.front();
			q.pop();
			if(current->is_leaf()){
				current->expand();
			}else{
				for(int i = 0; i < 4; i++){
					q.push(current->get_child(i));
				}
			}
		}
		tree_height++;
		state = State::nomal;
	}

	PetSummary Pet::getSummary() const {
		PetSummary summary;
		double load_factor_sum = 0.0;
		std::queue<PetNode*> q;
		q.push(root);
		while(!q.empty()){
			PetNode* current = q.front();
			q.pop();
			if(current->is_leaf()){
				summary.leaf_count++;
				Block_Monitor monitor = current->getBlockMonitor();
				load_factor_sum += monitor.load_factor;
				summary.memory_used += monitor.memory_used;
				summary.memory_in_theory += monitor.memory_in_theory;
			}else{
				for(int i = 0; i < 4; i++){
					q.push(current->get_child(i));
				}
			}
		}

		summary.average_load_factor =
			summary.leaf_count == 0 ? 0.0 : load_factor_sum / summary.leaf_count;
		return summary;
	}

	void Pet::debugPrint(bool show_details) const {
		PetSummary summary = getSummary();
		std::queue<PetNode*> q;
		q.push(root);
		while(!q.empty()){
			PetNode* current = q.front();
			q.pop();
			if(current->is_leaf()){
				if(show_details){
					current->debugPrint(summary.leaf_count);
				}
			}else{
				for(int i = 0; i < 4; i++){
					q.push(current->get_child(i));
				}
			}
		}
		printf("PET summary:\n");
		printf("Leaf count: %d\n", summary.leaf_count);
		printf("Average load factor: %.4f\n", summary.average_load_factor);
		printf("Memory used: %" PRIu64 " bytes\n", summary.memory_used);
		printf("Theoretical payload memory: %" PRIu64 " bytes\n", summary.memory_in_theory);

	}


}//namespace pet