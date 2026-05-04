#pragma once

#include<chrono>

#include"auxo.h"

//这个测试用于验证auxo的查询准确性

namespace pet {
	class Test2 {
	public:
		Test2();
		void solution();
	private:
		Auxo<int> auxo;
		std::vector<std::string> files = {
			"datas/truth_edges.txt",
			//数据输入文件
			//格式为u v w
			"datas/truth_answer.txt"
			//查询答案文件
			//格式为：
			//Edge Weights：
			//17 10 = 3
			//......
			//\n
			//Out Degrees:
			//0:21
			//......
			//\n
			//In Degrees:
			//1:20
			//......

		};
	};
}//namespace pet