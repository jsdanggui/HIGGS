/*  Copyright (C) 2020, STCS & CGCL(http://grid.hust.edu.cn/) and Huazhong University of Science and Technology(http://www.hust.edu.cn).
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *	   	http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 * */

#include "../headers/QueryFunction.h"
#include <iomanip>


int main(int argc, char* argv[]) {
	cout << fixed;
#if defined(DEBUG) || defined(HINT)  
	cout << setprecision(7);
	timeval main_start, main_end;
	gettimeofday( &main_start, NULL);

	for (int i = 0; i < argc; i++) {
		cout << argv[i] << " ";
	}
	cout << endl << endl;
#endif

string prefix = "";
#if defined(MEM)
	prefix = "MEM";
#endif
	// HORAE_VAR varibles
	time_type startTime;  
	uint32_t width, depth;
	//granlength is time slice length
	uint32_t granularityLength =1 , gl = 1, slot = 2, fingerprintLen;
	string back_addr = "";
	string cl = "";


	int dataset = 3;
	string filename;		// dataset filepath, test file folder path , output file folder path
	string nodeSrcName, nodeDstName, edgeName;
	string dataset_name;
	vector<int> num;

	int edgeTestFlag = 1;
	int nodeTestFlag = 0;
	int subgraphQueryFlag = 0;
	int pathQueryFlag = 0;
	bool parallel_insert = true;				// the flag of parallel inserting
	int line = 0;

	uint32_t row_addrs = 4, column_addrs = 4;
	bool kick = false, cache_align = false;
	string fileDir = "../build/result/";
	
	// Command-line parameters
	for (int i = 0; i < argc; i++) {
		if (strcmp(argv[i], "-w") == 0) {
			width = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-d") == 0) {
			depth = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-dataset") == 0) {
			dataset = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-slot") == 0) {
			slot = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-fplength") == 0) {
			fingerprintLen = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-para_ins") == 0) {
			parallel_insert = true;
		}
		if (strcmp(argv[i], "-seq_ins") == 0) {
			parallel_insert = false;
		}
		if (strcmp(argv[i], "-row_addrs") == 0) {
			row_addrs = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-col_addrs") == 0) {
			column_addrs = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-kick") == 0) {
			kick = true;
		}
		if (strcmp(argv[i], "-cache_align") == 0) {
			cache_align = true;
		}
		if(strcmp(argv[i], "-outputDir") == 0)	
		{
			fileDir = argv[++i];
		}
		if(strcmp(argv[i], "-edgeQuery") == 0)	
		{
			edgeTestFlag = true;
		}
		if(strcmp(argv[i], "-nodeQuery") == 0)	
		{
			nodeTestFlag = true;
		}
		if(strcmp(argv[i], "-subgraphQuery") == 0)	
		{
			subgraphQueryFlag = true;
		}
		if(strcmp(argv[i], "-pathQuery") == 0)	
		{
			pathQueryFlag = true;
		}
	}
	if (cache_align) {
		back_addr = "_Horae-" + to_string(row_addrs) + "x" + to_string(column_addrs / 2) + "x" + "2-cache";
	}
	else {
		back_addr = "_Horae-" + to_string(row_addrs) + "x" + to_string(column_addrs);
	}
	if (kick) {
		back_addr += ("-kick" + cl + "-res");
	}
	else {
		back_addr += (cl + "-res");
	}

#if defined(MEM)
	back_addr += "-MEM";
#endif
	
	// Due to the close correlation between $Z$ and the degree of conflicts, we configured parameter $d_{1}$ to $16$ and $F_{1}$ to $19$ 
	// to ensure that the $Z$ value of the HIGGS aligns with those of the baselines. (details refer to HIGGS's paper about parameters setting)
	// Therefore, We need to make sure that the value of width * (2^fingerprintLen) is basically the same
	switch (dataset) {
		case 1:
			filename = "./stackoverflow.txt";
			nodeSrcName = "./stackTestData/";
			nodeDstName = "./stackTestData/";
		 	edgeName = "./stackTestData/";
			dataset_name = "stack";
			width = 5656;
			depth = 5656;
			fingerprintLen = 10;
			break;
		case 2:
			filename = "./wiki.txt";
			nodeSrcName = "./wikiTestData/";
			nodeDstName = "./wikiTestData/";
			edgeName = "./wikiTestData/";
			dataset_name = "wiki";
			width = 3536;
			depth = 3536;
			fingerprintLen = 11;
			break;
		case 3:
			filename = "../../dataset/trainSet/Lkml.txt";
			nodeSrcName = "../../dataset/testSet/Lkml/";
			nodeDstName = "../../dataset/testSet/Lkml/";
			edgeName = "../../dataset/testSet/Lkml/";
			dataset_name = "lkml";
			width = 740; 
			depth = 740;
			fingerprintLen = 13;
			break;
		default:
		break;
	}

	startTime = getDatasetStartTime(filename);
	HORAE_VAR horae_var = {startTime, granularityLength, gl, width, depth, fingerprintLen, row_addrs, column_addrs, kick, cache_align};
	updateGroudTruth(filename,0,startTime,granularityLength);
	updateGroudTruth(filename,1,startTime,granularityLength);

	if (parallel_insert) {
		timeval paraInsertStart, paraInsertEnd;
 		gettimeofday( &paraInsertStart, NULL);
		horaeParallelInsert(horae_var, filename);
		gettimeofday( &paraInsertEnd, NULL);
		long long paraInsertAllTime =  (paraInsertEnd.tv_sec - paraInsertStart.tv_sec) * 1000000LL + (paraInsertEnd.tv_usec - paraInsertStart.tv_usec);//us
		cout<<"paraInsertAllTime= "<<paraInsertAllTime<<"us"<<endl;
		cout<<"memory = "<<memoryAllUse*1.0/1024/1024<<endl;
	}
	else {
		timeval seqInsertStart, seqInsertEnd;
		gettimeofday( &seqInsertStart, NULL);
		horaeSequentialInsert(horae_var, filename);
		gettimeofday( &seqInsertEnd, NULL);
		long long seqInsertAllTime = (seqInsertEnd.tv_sec - seqInsertStart.tv_sec) * 1000000LL + (seqInsertEnd.tv_usec - seqInsertStart.tv_usec);//us
		cout<<"seqInsertAllTime= "<<seqInsertAllTime<<"us"<<endl;
		cout<<"memory = "<<memoryAllUse*1.0/1024/1024<<endl;
	}
	if(edgeTestFlag){
		edgeQueryTest(edgeName, dataset_name, startTime, prefix, fileDir);
	}
	if(nodeTestFlag){
		nodeQueryTest(nodeSrcName, nodeDstName, dataset_name, startTime, prefix, fileDir);
	}
	return 0;
}
