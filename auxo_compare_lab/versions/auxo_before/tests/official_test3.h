#pragma once

#include<chrono>

#include"auxo.h"

//这个测试用来查看auxo在插入大规模数据后的内存情况

namespace pet {
	class Test3 {
	public:
		Test3();
		void solution();
		//文件格式：每行三个数，分别是u v w，表示一条边(u,v)权重为w
		//综合考虑，测试文件中有1e7条边，节点为5e5，权重均为1
	private:
		Auxo<int> auxo;
		std::vector<std::string> files = {
			"datas/data_1e5.txt"
			//"datas/data_1e8.txt"//实际上只有1e7条边
		};
	};
}//namespace pet