#pragma once

#include<chrono>

#include"auxo.h"

/*这个测试用于验证auxo的时间性能*/
namespace pet {
	class Test1 {
	public:
		Test1();
		void solution();
		//分别从四个文件中读数据
		//数据格式：u v w
		//每组数据所有边测插入和查询，抽1% 的点做入度出度查询
		//计算平均用时
	private:
		Auxo<int> auxo;
		std::vector<std::string> files = {
			"datas/data_1e4.txt",
			"datas/data_1e5.txt",
			"datas/data_1e6.txt",
			"datas/data_skew.txt"
		};
	};
}//namespace pet