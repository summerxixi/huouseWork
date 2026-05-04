#pragma once

#include<chrono>

#include"auxo.h"

//这个测试使用的是真实的数据，而非构造数据，大小约27mb

namespace pet {
	class Test4 {
	public:
		Test4();
		void solution();
		
	private:
		Auxo<int> auxo;
		std::vector<std::string> files = {
			"datas/rawdata.txt",
			//文件格式为每行四个数，分别是u v w t，表示一条边(u,v)权重为w，时间戳为t
			//本测试忽略t
			"datas/edgeQueryTest.txt",
			//文件格式为每行三个数，分别是u v w，表示一条边(u,v)权重为w
			"datas/nodeInQueryTest.txt",
			"datas/nodeOutQueryTest.txt"
			//文件格式为每行两个数，分别是u w，表示查询节点u的出度或入度是否为w
		};
	};
}//namespace pet