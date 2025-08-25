#ifndef QUERYFUNCTION_H
#define QUERYFUNCTION_H

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <thread>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h> //_access fun

#include "Horae.h"


const int query_data_pairs = 100000;

struct HORAE_VAR { 
	time_type startTime;
	uint32_t granularityLength;
	uint32_t gl;
	uint32_t width;
	uint32_t depth;
	uint32_t fingerprintLen;
	uint32_t row_addrs;
	uint32_t col_addrs;
	bool kick;
	bool cache_align;
};

struct QueryPairData {
	uint64_t source;
	uint64_t destination;
	time_type start_time;
	time_type end_time;
};

struct testNode
{
    int time;
    int weight;
    testNode(int t,int w):time(t),weight(w){}
};

map<tuple<int64_t,int64_t,time_type>,weight_type>mp;

map<pair<uint32_t,uint32_t>,vector<testNode>>tn;
map<uint32_t,vector<testNode>>srcNode;
map<uint32_t,vector<testNode>>dstNode;
void updateGroudTruth(string fileName,int type,int timeStart,int timeInterval)
{
	ifstream ifs;
	ifs.open(fileName);
	uint32_t src,dst;
    int weight,time;
	int timePeriod;
	
	if(type == 0)
	{
		while(!ifs.eof())
		{
			ifs>>src>>dst>>weight>>time;
			if(ifs.fail())
			{
				break;
			}
			timePeriod = ceil((double)(time- timeStart)/(double)timeInterval);
			pair<uint32_t,uint32_t>pr = make_pair(src,dst);
			int vSize = tn[pr].size();
			if(vSize!=0)
			{
				if(tn[pr][vSize-1].time == timePeriod)
				{
					tn[pr][vSize-1].weight+=weight;
				}
				else
				{
					testNode temp(timePeriod,tn[pr][vSize-1].weight+weight);
					tn[pr].push_back(temp);
				}
			}
			else
			{
				testNode temp(timePeriod,weight);
				tn[pr].push_back(temp);
			}
		}
	}
	else
	{
		while(!ifs.eof())
		{
			ifs>>src>>dst>>weight>>time;
			if(ifs.fail())
				break;
			
			timePeriod = ceil((double)(time- timeStart)/(double)timeInterval);
			int srcSize = srcNode[src].size();
			int dstSize = dstNode[dst].size();
			if(srcSize!=0)
			{
				if(srcNode[src][srcSize-1].time == timePeriod)
				{
					srcNode[src][srcSize-1].weight+=weight;
				}
				else
				{
					testNode temp(timePeriod,srcNode[src][srcSize-1].weight+weight);
					srcNode[src].push_back(temp);
				}
			}
			else
			{
				testNode temp(timePeriod,weight);
				srcNode[src].push_back(temp);
			}

            if(dstSize!=0)
			{
				if(dstNode[dst][dstSize-1].time == timePeriod)
				{
					dstNode[dst][dstSize-1].weight+=weight;
				}
				else
				{
					testNode temp(timePeriod,dstNode[dst][dstSize-1].weight+weight);
					dstNode[dst].push_back(temp);
				}
			}
			else
			{
				testNode temp(timePeriod,weight);
				dstNode[dst].push_back(temp);
			}

		}
	}
	ifs.close();
}

int getEdgeRealValue(uint32_t s,uint32_t d,int timeStart,int timeEnd)
{
	pair<uint32_t,uint32_t>pr = make_pair(s,d);
	int weightStart,weightEnd,weightReal;
	if(tn[pr].size() == 0)
		return 0;
	auto it = lower_bound(tn[pr].begin(),tn[pr].end(),timeStart,[](const testNode& a, int target){return a.time<target;});
	auto its = lower_bound(tn[pr].begin(),tn[pr].end(),timeEnd,[](const testNode& a, int target){return a.time<target;});
	if(its == tn[pr].end())
	{
		weightEnd = tn[pr][tn[pr].size()-1].weight;
	}
	else if((*its).time == timeEnd)
	{
		weightEnd = (*its).weight;
	}
	else
	{
		if(its == tn[pr].begin())
		{
			weightEnd =0;
		}
		else
		{
			weightEnd = (*(its-1)).weight;
		}

	}
	if(it == tn[pr].begin())
	{
		weightStart = 0;
	}
	else
	{
		weightStart = (*(it-1)).weight;
	}
	weightReal = weightEnd -weightStart;
	return weightReal;
}

int getNodeRealValue(uint32_t s,int timeStart,int timeEnd,int type)//0 代表源节点查询出度权重，1代表另一个
{
	if(!type)
	{
		if(srcNode[s].size() == 0){
			return 0;
		}
		int weightStartSrc,weightEndSrc,weightRealSrc;
		auto itSrc = lower_bound(srcNode[s].begin(),srcNode[s].end(),timeStart,[](const testNode& a, int target){return a.time<target;});
		auto itsSrc = lower_bound(srcNode[s].begin(),srcNode[s].end(),timeEnd,[](const testNode& a, int target){return a.time<target;});
		if(itsSrc == srcNode[s].end())
		{
			weightEndSrc = srcNode[s][srcNode[s].size()-1].weight;
		}
		else if((*itsSrc).time == timeEnd)
		{
			weightEndSrc = (*itsSrc).weight;
		}
		else
		{
			if(itsSrc == srcNode[s].begin())
			{
				weightEndSrc =0;
			}
			else
			{
				weightEndSrc = (*(itsSrc-1)).weight;
			}

		}
		if(itSrc == srcNode[s].begin())
		{
			weightStartSrc = 0;
		}
		else
		{
			weightStartSrc = (*(itSrc-1)).weight;
		}
		weightRealSrc = weightEndSrc -weightStartSrc;
		return weightRealSrc;
	}
	else
	{
		if(dstNode[s].size() == 0) return 0;
		int weightStartDst,weightEndDst,weightRealDst;
		auto itDst = lower_bound(dstNode[s].begin(),dstNode[s].end(),timeStart,[](const testNode& a, int target){return a.time<target;});
		auto itsDst = lower_bound(dstNode[s].begin(),dstNode[s].end(),timeEnd,[](const testNode& a, int target){return a.time<target;});
		if(itsDst == dstNode[s].end())
		{
			weightEndDst = dstNode[s][dstNode[s].size()-1].weight;
		}
		else if((*itsDst).time == timeEnd)
		{
			weightEndDst = (*itsDst).weight;
		}
		else
		{
			if(itsDst == dstNode[s].begin())
			{
				weightEndDst =0;
			}
			else
			{
				weightEndDst = (*(itsDst-1)).weight;
			}

		}
		if(itDst == dstNode[s].begin())
		{
			weightStartDst = 0;
		}
		else
		{
			weightStartDst = (*(itDst-1)).weight;
		}
		weightRealDst = weightEndDst -weightStartDst;
		return weightRealDst;
	}
}


long long sumSeqInsert = 0;
long long sumParaInsert = 0;
int dataNum = 0;

/******************* static variables *************************/
static Horae* horae_sequential;
static Horae* horae_parallel;
/******************* static variables *************************/
/***************** function declaration ***********************/
int isFolderExist(char* folder);
int createDirectory(char* sPathName);
int readRandomFileToDataArray(string file, QueryPairData dataArray[]);
// para/seq insert functions
int horaeSequentialInsert(HORAE_VAR var, string filename);
int insert_horae_parallel(Horae* pg, int64_t fpLength, int level, string filename, int line);
int insert_horae_parallel_not(Horae* pg, int64_t fpLength, int level, string filename, int line);
int horaeParallelInsert(HORAE_VAR var, string filename);
// para query functions
int edgeFrequenceHoraeTest_para(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write);
int edgeFrequenceHoraeTest_single(Horae* horae, string input_dir, string output_dir, string dataset_name, int num, int query_times, bool write);
int edgeExistenceHoraeTest_para(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag);
int edgeExistenceHoraeTest_single(Horae* horae, string input_dir, string output_dir, string dataset_name, int num, int query_times, bool write, int flag);
int nodeFrequenceHoraeTest_para(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag, int line);
int nodeFrequenceHoraeTest_single(Horae* horae, string input_dir, string output_dir, string dataset_name, int num, int query_times, bool write, int flag, int line);
// seq query functions
int edgeFrequenceHoraeTest_seq(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write);
int edgeExistenceHoraeTest_seq(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag);
int nodeFrequenceHoraeTest_seq(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag, int line);
int simpleEdgeQuerySeq(uint32_t s,uint32_t d,time_type start, time_type end);
int simpleEdgeQueryPara(uint32_t s,uint32_t d,time_type start, time_type end);
int simpleNodeQuerySeq(uint32_t s,int type,time_type start, time_type end);
int simpleNodeQueryPara(uint32_t s,int type,time_type start, time_type end);
// void subGraphQuery(string datasetName, int startTime, int granularityLength);
// void testIrregular(int startTime, int granularityLength);
void getTestValue(uint32_t s,uint32_t d);
int testBuffer(uint32_t s,int type,time_type start,time_type end);
// query functions that the main function called
void edgeFrequenceHoraeTest(bool para_query, Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write);
void edgeExistenceHoraeTest(bool para_query, Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag);
void nodeFrequenceHoraeTest(bool para_query, Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag, int line);
void testIrregularVar(string prefix);
void testIrregularExp(string prefix);
void deletePart(string fileName, string datasetName, int timeStart, HORAE_VAR& horae_var, string prefix);
time_type getDatasetStartTime(string datasetPath);
void deleteOp(string fileName, int timeStart);
void nodeQueryTest(string nodeSrcName, string nodeDstName, string datasetName, int timeStart, string prefix);
void edgeQueryTest(string edgeName, string datasetName, int timeStart, string prefix);
/***************** function declaration ***********************/
int isFolderExist(char* folder) {
	int ret = 0;
	ret = access(folder, R_OK | W_OK);
	if (ret == 0)
		ret = 1;
	else
		ret = 0;
	return ret;
}

int createDirectory(char* sPathName) {
	char DirName[256];
	strcpy(DirName, sPathName);
	int i, len = strlen(DirName);
	if (DirName[len - 1] != '/')
		strcat(DirName, "/");
	len = strlen(DirName);
	for (i = 1; i < len; i++) {
		if (DirName[i] == '/') {
			DirName[i] = 0;
			int a = access(DirName, F_OK);
			if (a == -1) {
				mkdir(DirName, 0755);
			}
			DirName[i] = '/';
		}
	}
	return 0;
}

uint64_t count_lines(string file) {  // count file lines
	ifstream readFile;
	uint64_t n = 0;
	char line[512];
	string temp;
	readFile.open(file, ios::in);	// ios::in means that open file with readonly 
	if(readFile.fail()) { 			// open file error, return 0
		cout << "error in opening file" << endl;
		return 0;
	}
	else { 							// the file exists
		while(getline(readFile,temp))
			n++;
	}
	readFile.close();
	return n;
}

#if defined(DEBUG) || defined(TINSTIME) || defined(BINSTIME) || defined(HINT)
void progress_bar(int n) {
	int i = 0;
	char bar[102];
	const char *lable = "|/-\\";
	bar[0] = 0;
	while (i < n) {
		bar[i] = '#';
		i++;
		bar[i] = 0;
	}
	printf("\r[%-100s][%d%%][%c]", bar, i, lable[i%4]);
	fflush(stdout);
	return;
}
#endif

int horaeSequentialInsert(HORAE_VAR var, string filename) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << filename << endl;
		return -1;
	}
	
	horae_sequential = new Horae(var.startTime, var.granularityLength, var.gl, var.width, var.depth, var.fingerprintLen, var.cache_align, var.kick, var.row_addrs, var.col_addrs);	
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1, level = 0, datanum = 0;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		horae_sequential->insert(s, d, w, t);
		datanum++;
	
	}
	ifs.close();
	return 0;
}

int insert_horae_parallel(Horae* pg, int64_t fpLength, int level, string filename, int line) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "error in open file " << endl;
		return -1;
	}
	ifs.seekg(fpLength);
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1;
	int tempLevel =level;
// #ifdef DEBUG
// 	int tag = 1;
// #endif
	//thread* child = NULL;
	vector<thread*>childs;
	int datanum = line;
// #if defined(DEBUG) || defined(BINSTIME)
// 	timeval bpoint_start, bpoint_end;
// 	gettimeofday( &bpoint_start, NULL);
// #endif
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
// #ifdef DEBUG
// 		if(tag == 1) {
// 			cout << "(" << s << ", " << d << ", " << w << ", " << t << ") ---- " << " level = " << level << endl;
// 			tag = 0;
// 		}
// #endif
		int tt = ceil((double)(t - pg->getStartTime()) / (double)pg->getTimesliceLength());
#ifdef MEM
		if ((flag == 1) && (tt > 2 * pg->getLayer(level)->getGranularity())) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
	// #if defined(DEBUG) || defined(TINSTIME)
	// 		timeval matrix_s1, matrix_e1;
	// 		gettimeofday( &matrix_s1, NULL);
	// #endif
			// Layer* gs = new Layer(*(pg->getLayer(level)), level+1);
		while(tt > 2 * pg->getLayer(level)->getGranularity())
		{
			Layer* gs = NULL;
			#ifdef SUCPRE
					gs = new LayerSucPreClass((LayerSucPreClass *)pg->getLayer(level), level + 1);
			#elif SUCPREMAP
					gs = new LayerSucPreMapClass((LayerSucPreMapClass *)pg->getLayer(level), level + 1);
			#else
					gs = new LayerSucClass((LayerSucClass *)pg->getLayer(level), level + 1);
			#endif
			pg->addLayer(gs);
			level++;
			pg->levelInsert(level, s, d, w, t);
		}
		for(int i=tempLevel+1;i<=level-1;i++)
		{
			thread* child = new thread(insert_horae_parallel_not, pg, length, i, filename, line);
			childs.push_back(child);
		}
		thread* child = new thread(insert_horae_parallel, pg, length, level, filename, line);
		childs.push_back(child);
			
#else
		if ((flag == 1) && (tt > pg->getLayer(level)->getGranularity())) {
			// cout<<"oriTime = "<<t<<" timeP = "<<tt<<endl;
			// cout<<"gran = "<<horae_parallel->getLayer(level)->getGranularity()<<endl;
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
	// #if defined(DEBUG) || defined(TINSTIME)
	// 		timeval matrix_s1, matrix_e1;
	// 		gettimeofday( &matrix_s1, NULL);
	// #endif
			while(tt>pg->getLayer(level)->getGranularity())
			{
				Layer* gs = NULL;
				#ifdef SUCPRE
						gs = new LayerSucPreClass((LayerSucPreClass *)pg->getLayer(level));
				#elif SUCPREMAP
						gs = new LayerSucPreMapClass((LayerSucPreMapClass *)pg->getLayer(level));
				#else
						gs = new LayerSucClass((LayerSucClass *)pg->getLayer(level));
				#endif
				pg->addLayer(gs);
				level++;
				pg->levelInsert(level, s, d, w, t);
				
			}
			for(int i=tempLevel+1;i<=level-1;i++)
			{
				thread* child = new thread(insert_horae_parallel_not, pg, length, i, filename, line);
				childs.push_back(child);
			}

			thread* child = new thread(insert_horae_parallel, pg, length, level, filename, line);
			childs.push_back(child);

			
#endif
	// #if defined(DEBUG) || defined(TINSTIME)
	// 		gettimeofday( &matrix_e1, NULL);
	// 		double matrix_time1 = (matrix_e1.tv_sec - matrix_s1.tv_sec) +  (matrix_e1.tv_usec - matrix_s1.tv_usec) / 1000000.0;
	// 		cout << "Level " << (level + 1) << ", Line = " << line << ", Matrix Time = " << matrix_time1 << " s" << endl;
	// #endif
			
			// cout<<"gran:="<<gs->getGranularity()<<endl;
			// cout<<"width= "<<gs->getWidth()<<endl;
			// cout<<"depth= "<<gs->getDepth()<<endl;
			// cout<<"layer= "<<gs->getLayerIndex()<<endl;
			
			
	// #ifdef DEBUG
	// 		cout << "(" << s << ", " << d << ", " << w << ", " << t << ") -- " << " level = " << level << endl;
	// #endif
			
		}
		// if(level == 1)
		// {
		// 	cout<<"readyProcess= "<<datanum<<endl;
		// 	Layer* gh = pg->getLayer(level);
		// 	cout<<gh->getGranularity()<<endl;
		// }
		pg->levelInsert(tempLevel, s, d, w, t);
		// if(level == 1)
		// {
		// 	cout<<"hasProcess= "<<datanum<<endl;
		// 	Layer* gh = pg->getLayer(level);
		// 	cout<<gh->getGranularity()<<endl;
		// }
		datanum++;
		//for test
		// if(datanum % 1000000 == 0)
		// {
		// 	cout<<"num1 = "<<datanum<<" layer1 = "<<tempLevel<<endl;
		// }
		//cout<<"datanum = "<<datanum<<endl;
		
		
// #if defined(DEBUG) || defined(BINSTIME)
// 		if (datanum % 10000000 == 0) {
// 			gettimeofday( &bpoint_end, NULL);
// 			double bpoint_time = (bpoint_end.tv_sec - bpoint_start.tv_sec) +  (bpoint_end.tv_usec - bpoint_start.tv_usec) / 1000000.0;
// 			cout << "Level " << level << ", datanum = " << datanum << ", Break Point Time = " << bpoint_time << " s" << endl;
// 			gettimeofday( &bpoint_start, NULL);
// 		}
// #endif
	}
	// cout<<"curlayer1 = "<<tempLevel<<" datanum1 = "<<datanum<<endl;
	// cout<<"hasEnd= "<<level<<endl;
// #if defined(DEBUG) || defined(BINSTIME)
// 	gettimeofday( &bpoint_end, NULL);
// 	double bpoint_time = (bpoint_end.tv_sec - bpoint_start.tv_sec) +  (bpoint_end.tv_usec - bpoint_start.tv_usec) / 1000000.0;
// 	cout << "Level " << level << ", datanum = " << datanum << ", Break Point Time = " << bpoint_time << " s" << endl;
// #endif
// #if defined(DEBUG) || defined(HINT)
// 	cout << "level " << level << " data insert = " << datanum << endl;
// 	cout << "level " << level << "finished!" << endl;
// #endif
	for(int i=0;i<childs.size();i++)
	{
		childs[i]->join();
	}
// #if defined(DEBUG) || defined(HINT)
// 	cout << "level " << level << "finished!!!" << endl;
// #endif
	for(int i=0;i<childs.size();i++)
	{
		delete childs[i];
	}
	return 0;
}

int insert_horae_parallel_not(Horae* pg, int64_t fpLength, int level, string filename, int line) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "error in open file " << endl;
		return -1;
	}
	ifs.seekg(fpLength);
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1;
	thread* child = NULL;
	int datanum = line;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		pg->levelInsert(level, s, d, w, t);
		datanum++;
		//for test
		// if(datanum % 1000000 == 0)
		// {
		// 	cout<<"num = "<<datanum<<" layer = "<<level<<endl;
		// }
	}
	// cout<<"curlayer = "<<level<<" datanum = "<<datanum<<endl;
	return 0;
}

int horaeParallelInsert(HORAE_VAR var, string filename) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << filename << endl;
		return -1;
	}

	horae_parallel = new Horae(var.startTime, var.granularityLength, var.gl, var.width, var.depth, var.fingerprintLen, var.cache_align, var.kick, var.row_addrs, var.col_addrs);
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1, level = 0, datanum = 0;
	vector<thread*>childs;

	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;

		int tt = ceil((double)(t - var.startTime) / (double)var.granularityLength);



#ifdef MEM
		if ((flag == 1) && (tt > 2 * (horae_parallel->getLayer(level)->getGranularity()))) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
		while(tt> 2 * (horae_parallel->getLayer(level)->getGranularity()))
		{
			Layer* gs = NULL;
			#ifdef SUCPRE
					gs = new LayerSucPreClass((LayerSucPreClass *)horae_parallel->getLayer(level), level + 1);
			#elif SUCPREMAP
					gs = new LayerSucPreMapClass((LayerSucPreMapClass *)horae_parallel->getLayer(level), level + 1);
			#else
					gs = new LayerSucClass((LayerSucClass *)horae_parallel->getLayer(level), level + 1);
			#endif

			horae_parallel->addLayer(gs);
			level++;
			horae_parallel->levelInsert(level, s, d, w, t);
		}
		for(int i=1;i<=level-1;i++)
		{
			thread* child = new thread(insert_horae_parallel_not, horae_parallel, length, i, filename, line);
			childs.push_back(child);
		}
		thread* child = new thread(insert_horae_parallel, horae_parallel, length, level, filename, line);
		childs.push_back(child);	
		
#else
		if ((flag == 1) && (tt > (horae_parallel->getLayer(level)->getGranularity()))) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
		while(tt > (horae_parallel->getLayer(level)->getGranularity()))
		{
			Layer* gs = NULL;
			#ifdef SUCPRE
					gs = new LayerSucPreClass((LayerSucPreClass *)horae_parallel->getLayer(level));
			#elif SUCPREMAP
					gs = new LayerSucPreMapClass((LayerSucPreMapClass *)horae_parallel->getLayer(level));
			#else
					gs = new LayerSucClass((LayerSucClass *)horae_parallel->getLayer(level));
			#endif
			horae_parallel->addLayer(gs);
			level++;
			horae_parallel->levelInsert(level, s, d, w, t);
		}
		for(int i=1;i<=level-1;i++)
		{
			thread* child = new thread(insert_horae_parallel_not, horae_parallel, length, i, filename, line);
			childs.push_back(child);
		}
		thread* child = new thread(insert_horae_parallel, horae_parallel, length, level, filename, line);
		childs.push_back(child);
			
#endif
			
		}
		horae_parallel->levelInsert(0, s, d, w, t);
		datanum++;
		// if(datanum % 100000 == 0) cout<<datanum<<endl;
	}
	for(int i=0;i<childs.size();i++)
	{
		childs[i]->join();
	}
	for(int i=0;i<childs.size();i++)
	{
		delete childs[i];
	}
	ifs.close();
	return 0;
}
int readRandomFileToDataArray(string file, QueryPairData dataArray[]) {
	ifstream randomFile;
	randomFile.open(file);
	if (!randomFile.is_open()) {
		cout << "Error in open file, Path = " << file << endl;
		return -1;
	}
	int datanum = 0;
	int64_t startPoint, endPoint, timeStart, timeEnd;
	while (!randomFile.eof()) {
		randomFile >> startPoint >> endPoint >> timeStart >> timeEnd;
		if(randomFile.fail())
			break;
		dataArray[datanum].source = startPoint;
		dataArray[datanum].destination = endPoint;
		dataArray[datanum].start_time = timeStart;
		dataArray[datanum].end_time = timeEnd;
		datanum++;
		// if(datanum > query_data_pairs) {
		// 	cout << "the input data is more than the range of the array" << endl;
		// 	break;
		// }
	}
	randomFile.close();
	return datanum;
}


int edgeFrequenceHoraeTest_single(Horae* horae, string input_dir, string output_dir, string dataset_name, int num, int query_times, bool write) {
	string input_file_prefix = dataset_name + "_random_edge_frequence_";
	string input_file_suffix = "_sorted.txt";
	string output_file_prefix = dataset_name + "_edge_frequence_horae_";
	string output_file_suffix = "_res.txt";
	string time_file_suffix = "_time.txt";
	//edge query process
	QueryPairData* dataArray = new QueryPairData[query_data_pairs];
	int datanum = readRandomFileToDataArray(input_dir + input_file_prefix + to_string(num) + input_file_suffix, dataArray);
#if defined(DEBUG) || defined(HINT)
	cout << "****************** timeslot = " << num << " ******************" << endl;
#endif
	ofstream resultFile, timeFile;
	if (write) {
		char dir_path[FILENAME_MAX];
		strcpy(dir_path, output_dir.c_str());
		if (createDirectory(dir_path) != 0) {
			cout << "createDirectory error" << endl;
			return -1;
		}
		resultFile.open(output_dir + output_file_prefix + to_string(num) + output_file_suffix);
		if (!resultFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + output_file_prefix + to_string(num) + output_file_suffix) << endl;
			return -1;
		}
		timeFile.open(output_dir + output_file_prefix + to_string(num) + time_file_suffix);
		if (!timeFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + output_file_prefix + to_string(num) + time_file_suffix) << endl;
			return -1;
		}
	}

	double sumTime = 0, sumTime_perquery = 0;
	timeval tp1, tp2;
	for (int m = 0; m < query_times; m++) {
		sumTime_perquery = 0;
		for (int n = 0; n < datanum; n++) {
			int64_t res;
			gettimeofday( &tp1, NULL);
			res = horae->edgeQuery(dataArray[n].source, dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);
			gettimeofday( &tp2, NULL);
			double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
			sumTime_perquery += delta_t;
			if (write && m == 0) {
				if(n == (datanum - 1)) {
					resultFile << res;
					timeFile  << delta_t;
					break;
				}
				else {
					resultFile << res << endl;
					timeFile  << delta_t << endl;
				}
			}
		}
		sumTime += (sumTime_perquery / (double)datanum);
	}
	if (write) {
		resultFile.flush();
		timeFile.flush();
		resultFile.close();
		timeFile.close();
	}
	delete[] dataArray;
#if defined(DEBUG) || defined(HINT)
	double mseconds = (double)(sumTime / (double)query_times) / 1000;
	printf("Timeslot = %d, Query Times = %d, Query Avg Time = %lf ms\n\n", num, query_times, mseconds);
#endif
	return 0;
}
int edgeFrequenceHoraeTest_para(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write) {
	vector<thread*> childs;
	thread* child = NULL;
	for(int i = 0; i < num.size(); i++) {
		child = new thread(edgeFrequenceHoraeTest_single, horae, input_dir, output_dir, dataset_name, num[i], query_times, write);
		childs.push_back(child);

	}
	for(int i = 0; i < childs.size(); i++) {
		if(childs[i] != NULL)
			childs[i]->join();
	}
	return 0;
}
int edgeExistenceHoraeTest_single(Horae* horae, string input_dir, string output_dir, string dataset_name, int num, int query_times, bool write, int flag) {
	string input_file_prefix = "";
	string input_file_suffix = "";
	string output_file_prefix = "";
	string output_file_suffix = "";
	string time_file_suffix = "_time.txt";
	switch (flag)
	{
	case 1:
		input_file_prefix = "_random_edge_existence_";
		input_file_suffix = "_sorted.txt";
		output_file_prefix = "_edge_existence_horae_";
		output_file_suffix = "_res.txt";
		break;
	case 2:
		input_file_prefix = "_bool_";
		input_file_suffix = ".txt";
		output_file_prefix = "_bool_horae_";
		output_file_suffix = "_res.txt";
		break;
	default:
		break;
	}
	//edge query process
	QueryPairData* dataArray = new QueryPairData[query_data_pairs];
	int datanum = readRandomFileToDataArray(input_dir + dataset_name + input_file_prefix + to_string(num) + input_file_suffix, dataArray);
#if defined(DEBUG) || defined(HINT)
	cout << "****************** timeslot = " << num << " ******************" << endl;
#endif
	ofstream resultFile, timeFile;
	if (write) {
		char dir_path[FILENAME_MAX];
		strcpy(dir_path, output_dir.c_str());
		if (createDirectory(dir_path) != 0) {
			cout << "CreateDirectory error, Path = " << dir_path << endl;
			return -1;
		}
		resultFile.open(output_dir + dataset_name + output_file_prefix + to_string(num) + output_file_suffix);
		if (!resultFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + to_string(num) + output_file_suffix) << endl;
			return -1;
		}
		timeFile.open(output_dir + dataset_name + output_file_prefix + to_string(num) + time_file_suffix);
		if (!timeFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + output_file_prefix + to_string(num) + time_file_suffix) << endl;
			return -1;
		}
	}

	double sumTime = 0, sumTime_perquery = 0;
	int ones = 0;
	timeval tp1, tp2;
	for (int m = 0; m < query_times; m++) {
		sumTime_perquery = 0;
		for (int n = 0; n < datanum; n++) {
			int64_t res;
			gettimeofday( &tp1, NULL);
			res = horae->edgeQuery(dataArray[n].source, dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);
			gettimeofday( &tp2, NULL);
			double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
			sumTime_perquery += delta_t;
			if (write && m == 0) {
				if (res > 0) ones++;
				if(n == (datanum - 1)) {
					resultFile << ((res > 0) ? 1 : 0);
					timeFile  << delta_t;
					break;
				}
				else {
					resultFile << ((res > 0) ? 1 : 0) << endl;
					timeFile  << delta_t << endl;
				}
			}
		}
		sumTime += (sumTime_perquery / (double)datanum);
	}
	if (write) {
		resultFile.flush();			
		resultFile.close();
		timeFile.flush();
		timeFile.close();
	}
	delete[] dataArray;
#if defined(DEBUG) || defined(HINT)
	double mseconds = (double)(sumTime / (double)query_times) / 1000;
	printf("Timeslot = %d, Query Times = %d, Query Avg Time = %lf ms\n\n", num, query_times, mseconds);
#endif
	return 0;
}
int edgeExistenceHoraeTest_para(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag) {
	vector<thread*> childs;
	thread* child = NULL;
	for(int i = 0; i < num.size(); i++) {
		child = new thread(edgeExistenceHoraeTest_single, horae, input_dir, output_dir, dataset_name, num[i], query_times, write, flag);
		childs.push_back(child);

	}
	for(int i = 0; i < childs.size(); i++) {
		if(childs[i] != NULL)
			childs[i]->join();
	}
	return 0;
}
int nodeFrequenceHoraeTest_single(Horae* horae, string input_dir, string output_dir, string dataset_name, int num, int query_times, bool write, int flag, int line) {
	string input_file_prefix = "";
	string input_file_suffix = "";
	string output_file_prefix = "";
	string output_file_suffix = "";
	string time_file_suffix = "_time.txt";
	switch (flag)
	{
	case 1:
		input_file_prefix = "_random_node_frequence_in_";
		input_file_suffix = "_sorted.txt";
		output_file_prefix = "_node_frequence_in_";
		output_file_suffix = "_res.txt";
		break;
	case 2:
		input_file_prefix = "_random_node_frequence_out_";
		input_file_suffix = "_sorted.txt";
		output_file_prefix = "_node_frequence_out_";
		output_file_suffix = "_res.txt";
		break;
	default:
		break;
	}
	//node query process
	QueryPairData* dataArray = new QueryPairData[query_data_pairs];
	int datanum = readRandomFileToDataArray(input_dir + dataset_name + input_file_prefix + to_string(num) + input_file_suffix, dataArray);
#if defined(DEBUG) || defined(HINT)
	cout << "****************** timeslot = " << num << " ******************" << endl;
#endif
	ofstream resultFile, timeFile;
	if (write) {
		char dir_path[FILENAME_MAX];
		strcpy(dir_path, output_dir.c_str());
		if (createDirectory(dir_path) != 0) {
			cout << "CreateDirectory error, Path = " << dir_path << endl;
			return -1;
		}
		
		if(line == 0) {
			resultFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + output_file_suffix);
			if (!resultFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + output_file_suffix) << endl;
				return -1;
			}
			timeFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + time_file_suffix);
			if (!timeFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + time_file_suffix) << endl;
				return -1;
			}
		}
		else {	// append
			resultFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + output_file_suffix, ios::app);
			cout << "append " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + output_file_suffix) << endl;
			if (!resultFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + output_file_suffix) << endl;
				return -1;
			}
			timeFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + time_file_suffix, ios::app);
			cout << "append " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + time_file_suffix) << endl;
			if (!timeFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num) + time_file_suffix) << endl;
				return -1;
			}
		}
	}

	double sumTime = 0, sumTime_perquery = 0;
	timeval tp1, tp2;
	for (int m = 0; m < query_times; m++) {
		sumTime_perquery = 0;
		for (int n = 0; n < datanum; n++) {
			if(m == 0 && n < line) 
				continue;
			int64_t res;
			gettimeofday( &tp1, NULL);
			res = horae->nodeQuery(dataArray[n].source, (int)dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);			
			gettimeofday( &tp2, NULL);
			double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
			sumTime_perquery += delta_t;
			if (write && m == 0) {
				if(n == (datanum - 1)) {
					resultFile << res;
					timeFile  << delta_t;
					break;
				}
				else {
					resultFile << res << endl;
					timeFile  << delta_t << endl;
				}
			}
		}
		sumTime += (sumTime_perquery / (double)datanum);
	}

	if (write) {
		resultFile.flush();
		timeFile.flush();
		resultFile.close();
		timeFile.close();
	}
	delete[] dataArray;
#if defined(DEBUG) || defined(HINT)
	double mseconds = (double)(sumTime / (double)query_times) / 1000;
	printf("Timeslot = %d, Query Times = %d, Query Avg Time = %lf ms\n\n", num, query_times, mseconds);
#endif
	return 0;
}
int nodeFrequenceHoraeTest_para(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag, int line) {
	vector<thread*> childs;
	thread* child = NULL;
	for(int i = 0; i < num.size(); i++) {
		child = new thread(nodeFrequenceHoraeTest_single, horae, input_dir, output_dir, dataset_name, num[i], query_times, write, flag, line);
		childs.push_back(child);

	}
	for(int i = 0; i < childs.size(); i++) {
		if(childs[i] != NULL)
			childs[i]->join();
	}
	return 0;
}

int edgeFrequenceHoraeTest_seq(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write) {
	string input_file_prefix = dataset_name + "_random_edge_frequence_";
	string input_file_suffix = "_sorted.txt";
	string output_file_prefix = dataset_name + "_edge_frequence_horae_";
	string output_file_suffix = "_res.txt";
	string time_file_suffix = "_time.txt";
	
	QueryPairData* dataArray = new QueryPairData[query_data_pairs];
	for (int i = 0; i < num.size(); i++) {
		//edge query process
		int datanum = readRandomFileToDataArray(input_dir + input_file_prefix + to_string(num[i]) + input_file_suffix,dataArray);
#if defined(DEBUG) || defined(HINT)
		cout << "****************** timeslot = " << num[i] << " ******************" << endl;
#endif
		ofstream resultFile, timeFile;
		if (write) {
			char dir_path[FILENAME_MAX];
			strcpy(dir_path, output_dir.c_str());
			if (createDirectory(dir_path) != 0) {
				cout << "createDirectory error" << endl;
				return -1;
			}
			resultFile.open(output_dir + output_file_prefix + to_string(num[i]) + output_file_suffix);
			if (!resultFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + output_file_prefix + to_string(num[i]) + output_file_suffix) << endl;
				return -1;
			}
			timeFile.open(output_dir + output_file_prefix + to_string(num[i]) + time_file_suffix);
			if (!timeFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + output_file_prefix + to_string(num[i]) + output_file_suffix) << endl;
				return -1;
			}
		}
		double sumTime = 0, sumTime_perquery = 0;
		timeval tp1, tp2;
		for (int m = 0; m < query_times; m++) {
			sumTime_perquery = 0;
			for (int n = 0; n < datanum; n++) {
				int64_t res;
				gettimeofday( &tp1, NULL);
				res = horae->edgeQuery(dataArray[n].source, dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);
				gettimeofday( &tp2, NULL);
				double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
				sumTime_perquery += delta_t;
				if (write && (m == 0)) {
					if(n == (datanum - 1)) {
						resultFile << res;
						timeFile  << delta_t;
						break;
					}
					else {
						resultFile << res << endl;
						timeFile  << delta_t << endl;
					}
				}
			}
			sumTime += (sumTime_perquery / (double)datanum);
		}
		if (write) {
			resultFile.flush();
			timeFile.flush();
			resultFile.close();
			timeFile.close();
		}
#if defined(DEBUG) || defined(HINT)
		cout << "Query Times = " << query_times << endl;
		cout << "Query Avg Time = " << (double)(sumTime / (double)query_times) / 1000 << "ms" << endl;
		cout << endl << endl;
#endif
	}
	delete[] dataArray;
	return 0;
}
int edgeExistenceHoraeTest_seq(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag) {
	string input_file_prefix = "";
	string input_file_suffix = "";
	string output_file_prefix = "";
	string output_file_suffix = "";
	string time_file_suffix = "_time.txt";
	switch (flag)
	{
	case 1:
		input_file_prefix = "_random_edge_existence_";
		input_file_suffix = "_sorted.txt";
		output_file_prefix = "_edge_existence_horae_";
		output_file_suffix = "_res.txt";
		break;
	case 2:
		input_file_prefix = "_bool_";
		input_file_suffix = ".txt";
		output_file_prefix = "_bool_horae_";
		output_file_suffix = "_res.txt";
		break;
	default:
		break;
	}
	QueryPairData* dataArray = new QueryPairData[query_data_pairs];
	for (int i = 0; i < num.size(); i++) {
		//edge query process
		int datanum = readRandomFileToDataArray(input_dir + dataset_name + input_file_prefix + to_string(num[i]) + input_file_suffix, dataArray);
#if defined(DEBUG) || defined(HINT)
		cout << "****************** timeslot = " << num[i] << " ******************" << endl;
#endif
		ofstream resultFile, timeFile;
		if (write) {
			char dir_path[FILENAME_MAX];
			strcpy(dir_path, output_dir.c_str());
			if (createDirectory(dir_path) != 0) {
				cout << "CreateDirectory error, Path = " << dir_path << endl;
				return -1;
			}
			resultFile.open(output_dir + dataset_name + output_file_prefix + to_string(num[i]) + output_file_suffix);
			if (!resultFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + to_string(num[i]) + output_file_suffix) << endl;
				return -1;
			}
			timeFile.open(output_dir + dataset_name + output_file_prefix + to_string(num[i]) + time_file_suffix);
			if (!timeFile.is_open()) {
				cout << "Error in open file, Path = " << (output_dir + output_file_prefix + to_string(num[i]) + time_file_suffix) << endl;
				return -1;
			}
		}

		double sumTime = 0, sumTime_perquery = 0;
		int ones = 0;
		timeval tp1, tp2;
		for (int m = 0; m < query_times; m++) {
			sumTime_perquery = 0;
			for (int n = 0; n < datanum; n++) {
				int64_t res;
				gettimeofday( &tp1, NULL);
				res = horae->edgeQuery(dataArray[n].source, dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);			
				gettimeofday( &tp2, NULL);
				double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
				sumTime_perquery += delta_t;
				if (write && (m == 0)) {
					if (res > 0) ones++;
					if(n == (datanum - 1)) {
						resultFile << ((res > 0) ? 1 : 0);
						timeFile  << delta_t;
						break;
					}
					else {
						resultFile << ((res > 0) ? 1 : 0) << endl;
						timeFile  << delta_t << endl;
					}
				}
			}
			sumTime += (sumTime_perquery / (double)datanum);
		}
		if (write) {
			resultFile.flush();			
			resultFile.close();
			timeFile.flush();
			timeFile.close();
		}
#if defined(DEBUG) || defined(HINT)
		cout << "ones: " << ones << endl;
		cout << "Query Times = " << query_times << endl;
		cout << "Query Avg Time = " << (double)(sumTime / (double)query_times) / 1000 << "ms" << endl;
		cout << endl << endl;
#endif
	}
	delete[] dataArray;
	return 0;
}
int nodeFrequenceHoraeTest_seq(Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag, int line) {
	string input_file_prefix = "";
	string input_file_suffix = "";
	string output_file_prefix = "";
	string output_file_suffix = "";
	string time_file_suffix = "_time.txt";
	switch (flag)
	{
	case 1:
		input_file_prefix = "_random_node_frequence_in_";
		input_file_suffix = "_sorted.txt";
		output_file_prefix = "_node_frequence_in_";
		output_file_suffix = "_res.txt";
		break;
	case 2:
		input_file_prefix = "_random_node_frequence_out_";
		input_file_suffix = "_sorted.txt";
		output_file_prefix = "_node_frequence_out_";
		output_file_suffix = "_res.txt";
		break;
	default:
		break;
	}
	QueryPairData* dataArray = new QueryPairData[query_data_pairs];
	for (int i = 0; i < num.size(); i++) {
		//node query process
		int datanum = readRandomFileToDataArray(input_dir + dataset_name + input_file_prefix + to_string(num[i]) + input_file_suffix, dataArray);
#if defined(DEBUG) || defined(HINT)
		cout << "****************** timeslot = " << num[i] << " ******************" << endl;
#endif
		ofstream resultFile, timeFile;
		if (write) {
			char dir_path[FILENAME_MAX];
			strcpy(dir_path, output_dir.c_str());
			if (createDirectory(dir_path) != 0) {
				cout << "CreateDirectory error, Path = " << dir_path << endl;
				return -1;
			}
			
			if(line == 0) {
				resultFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + output_file_suffix);
				if (!resultFile.is_open()) {
					cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + output_file_suffix) << endl;
					return -1;
				}
				timeFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + time_file_suffix);
				if (!timeFile.is_open()) {
					cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + time_file_suffix) << endl;
					return -1;
				}
			}
			else {	// append
				resultFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + output_file_suffix, ios::app);
				cout << "append " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + output_file_suffix) << endl;
				if (!resultFile.is_open()) {
					cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + output_file_suffix) << endl;
					return -1;
				}
				timeFile.open(output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + time_file_suffix, ios::app);
				cout << "append " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + time_file_suffix) << endl;
				if (!timeFile.is_open()) {
					cout << "Error in open file, Path = " << (output_dir + dataset_name + output_file_prefix + "horae_" + to_string(num[i]) + time_file_suffix) << endl;
					return -1;
				}
			}
		}

		double sumTime = 0, sumTime_perquery = 0;
		timeval tp1, tp2;
		for (int m = 0; m < query_times; m++) {
			sumTime_perquery = 0;
			for (int n = 0; n < datanum; n++) {
				if((m == 0) && (n < line)) 
					continue;
				int64_t res;
				gettimeofday( &tp1, NULL);
				res = horae->nodeQuery(dataArray[n].source, (int)dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);
				gettimeofday( &tp2, NULL);
				double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
				sumTime_perquery += delta_t;
				if (write && (m == 0)) {
					if(n == (datanum - 1)) {
						resultFile << res;
						timeFile  << delta_t;
						break;
					}
					else {
						resultFile << res << endl;
						timeFile  << delta_t << endl;
					}
				}
			}
			sumTime += (sumTime_perquery / (double)datanum);
		}
		if (write) {
			resultFile.flush();
			timeFile.flush();
			resultFile.close();
			timeFile.close();
		}
#if defined(DEBUG) || defined(HINT)
		cout << "Query Times = " << query_times << endl;
		cout << "Query Avg Time = " << (double)(sumTime / (double)query_times) / 1000 << "ms" << endl;
		cout << endl << endl;
#endif
	}
	delete[] dataArray;
	return 0;
}

void edgeFrequenceHoraeTest(bool para_query, Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write) {
	if(para_query)
		edgeFrequenceHoraeTest_para(horae, input_dir, output_dir, dataset_name, num, query_times, write);
	else 
		edgeFrequenceHoraeTest_seq(horae, input_dir, output_dir, dataset_name, num, query_times, write);
}
void edgeExistenceHoraeTest(bool para_query, Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag) {
	if(para_query)
		edgeExistenceHoraeTest_para(horae, input_dir, output_dir, dataset_name, num, query_times, write, flag);
	else 
		edgeExistenceHoraeTest_seq(horae, input_dir, output_dir, dataset_name, num, query_times, write, flag);
}
void nodeFrequenceHoraeTest(bool para_query, Horae* horae, string input_dir, string output_dir, string dataset_name, vector<int> num, int query_times, bool write, int flag, int line) {
	if(para_query)
		nodeFrequenceHoraeTest_para(horae, input_dir, output_dir, dataset_name, num, query_times, write, flag, line);
	else 
		nodeFrequenceHoraeTest_seq(horae, input_dir, output_dir, dataset_name, num, query_times, write, flag, line);
}

int edgeFrequenceFileTest(Horae* horae, string test_file, string output_dir, int query_times, bool write) {
	string output_file = "output_res.txt";
	string time_file = "output_time.txt";
	uint64_t lines = count_lines(test_file);
	QueryPairData* dataArray = new QueryPairData[lines + 10];
	
	//edge query process
	int datanum = readRandomFileToDataArray(test_file, dataArray);
	cout << "datanum = " << datanum << endl;
#if defined(DEBUG) || defined(HINT)
	cout << "****************** test_file = " << test_file << " ******************" << endl;
#endif
	ofstream resultFile, timeFile;
	if (write) {
		char dir_path[FILENAME_MAX];
		strcpy(dir_path, output_dir.c_str());
		if (createDirectory(dir_path) != 0) {
			cout << "createDirectory error" << endl;
			return -1;
		}
		resultFile.open(output_dir + "//" + output_file);
		if (!resultFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + "//" + output_file) << endl;
			return -1;
		}
		timeFile.open(output_dir + "//" + time_file);
		if (!timeFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + "//" + time_file) << endl;
			return -1;
		}
	}
	double sumTime = 0, sumTime_perquery = 0;
	timeval tp1, tp2;
	for (int m = 0; m < query_times; m++) {
		sumTime_perquery = 0;
		for (int n = 0; n < datanum; n++) {
			int64_t res;
			gettimeofday( &tp1, NULL);
			res = horae->edgeQuery(dataArray[n].source, dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);
			gettimeofday( &tp2, NULL);
			double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
			sumTime_perquery += delta_t;
			if (write && (m == 0)) {
				if(n == (datanum - 1)) {
					resultFile << res;
					timeFile  << delta_t;
					break;
				}
				else {
					resultFile << res << endl;
					timeFile  << delta_t << endl;
				}
			}
		}
		sumTime += (sumTime_perquery / (double)datanum);
	}
	if (write) {
		resultFile.flush();
		timeFile.flush();
		resultFile.close();
		timeFile.close();
	}
#if defined(DEBUG) || defined(HINT)
	cout << "Query Times = " << query_times << endl;
	cout << "Query Avg Time = " << (double)(sumTime / (double)query_times) / 1000 << "ms" << endl;
	cout << endl << endl;
#endif
	delete[] dataArray;
	return 0;
}
int nodeFrequenceFileTest(Horae* horae, string test_file, string output_dir, int query_times, bool write, int flag) {
	string tag = "node-";
	if (flag == 1) {
		tag += "in-";
	}
	if (flag == 2) {
		tag += "out-";
	}
	string output_file = tag + "output_res.txt";
	string time_file = tag + "output_time.txt";
	uint64_t lines = count_lines(test_file);
	QueryPairData* dataArray = new QueryPairData[lines + 10];
	
	// node query process
	int datanum = readRandomFileToDataArray(test_file, dataArray);
	cout << "datanum = " << datanum << endl;
#if defined(DEBUG) || defined(HINT)
	cout << "****************** test_file = " << test_file << " ******************" << endl;
#endif
	ofstream resultFile, timeFile;
	if (write) {
		char dir_path[FILENAME_MAX];
		strcpy(dir_path, output_dir.c_str());
		if (createDirectory(dir_path) != 0) {
			cout << "createDirectory error" << endl;
			return -1;
		}
		resultFile.open(output_dir + "//" + output_file);
		if (!resultFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + "//" + output_file) << endl;
			return -1;
		}
		timeFile.open(output_dir + "//" + time_file);
		if (!timeFile.is_open()) {
			cout << "Error in open file, Path = " << (output_dir + "//" + time_file) << endl;
			return -1;
		}
	}
	double sumTime = 0, sumTime_perquery = 0;
	timeval tp1, tp2;
	for (int m = 0; m < query_times; m++) {
		sumTime_perquery = 0;
		for (int n = 0; n < datanum; n++) {
			int64_t res;
			gettimeofday( &tp1, NULL);
			res = horae->nodeQuery(dataArray[n].source, (int)dataArray[n].destination, dataArray[n].start_time, dataArray[n].end_time);
			gettimeofday( &tp2, NULL);
			double delta_t = (tp2.tv_sec - tp1.tv_sec) * 1000000 +  (tp2.tv_usec - tp1.tv_usec);
			sumTime_perquery += delta_t;
			if (write && (m == 0)) {
				if(n == (datanum - 1)) {
					resultFile << res;
					timeFile  << delta_t;
					break;
				}
				else {
					resultFile << res << endl;
					timeFile  << delta_t << endl;
				}
			}
		}
		sumTime += (sumTime_perquery / (double)datanum);
	}
	if (write) {
		resultFile.flush();
		timeFile.flush();
		resultFile.close();
		timeFile.close();
	}
#if defined(DEBUG) || defined(HINT)
	cout << "Query Times = " << query_times << endl;
	cout << "Query Avg Time = " << (double)(sumTime / (double)query_times) / 1000 << "ms" << endl;
	cout << endl << endl;
#endif
	delete[] dataArray;
	return 0;
}


int simpleEdgeQuerySeq(uint32_t s,uint32_t d,time_type start,time_type end)
{
	return horae_sequential->edgeQuery(s,d,start,end);
}
int simpleEdgeQueryPara(uint32_t s,uint32_t d,time_type start,time_type end)
{
	return horae_parallel->edgeQuery(s,d,start,end);
}
int simpleNodeQuerySeq(uint32_t s,int type,time_type start,time_type end)//0 represent the src node,
{
	return horae_sequential->nodeQuery(s,type,start,end);
}
int simpleNodeQueryPara(uint32_t s,int type,time_type start,time_type end)
{
	return horae_parallel->nodeQuery(s,type,start,end);
}

int checkErr(uint32_t s,int type,time_type start,time_type end)
{
	return horae_parallel->nodeQueryTest(s,type,start,end);
}

int testBuffer(uint32_t s,int type,time_type start,time_type end)
{
	return horae_parallel->nodeQueryTestBuffer(s,type,start,end);
}

uint32_t getTestHash(string s,int type)
{
	return horae_parallel->getHashV(s,type);
}

time_type getDatasetStartTime(string datasetPath) {
	ifstream ifs;
	ifs.open(datasetPath);
	if(!ifs.is_open()) {
		cout << "Open dataset error! Path = " << datasetPath << endl;
		return -1;
	}
	int64_t s, d;
	weight_type w;
	time_type startTime;
	ifs >> s >> d >> w >> startTime;
	ifs.close();
	if(startTime > 0) 
		return startTime - 1;
	else
		return -1;
}


void testIrregularExp(string prefix){
	string trainExpPath = "synDataset/train/ex/dataset_a_";
    string testExpPath = "synDataset/test/ex/dataset_a_";
    string exp[6] = {"1.5", "1.8", "2.1", "2.4", "2.7", "3.0"};
    string testEdgeSuf = "_edge_test.txt";
    string testNodeSuf = "_node_test.txt";
	string folder = "./resultSyn/ex/";
	ofstream ofsUpdateTime;
    ofsUpdateTime.open(folder + prefix + "updateTime.txt");
    ofstream ofsMemory;
    ofsMemory.open(folder + prefix + "memory.txt");

    ofstream ofsAaeEdge;
    ofsAaeEdge.open(folder + prefix + "edgeAAE.txt");
    ofstream ofsAreEdge;
    ofsAreEdge.open(folder + prefix + "edgeARE.txt");
    ofstream ofsTimeEdge;
    ofsTimeEdge.open(folder + prefix + "edgeTime.txt");

    ofstream ofsAaeNode;
    ofsAaeNode.open(folder + prefix + "nodeAAE.txt");
    ofstream ofsAreNode;
    ofsAreNode.open(folder + prefix + "nodeARE.txt");
    ofstream ofsTimeNode;
    ofsTimeNode.open(folder + prefix + "nodeTime.txt");
	for(int i = 0; i < 6; i++){
		//清空全局
        tn.clear();
        dstNode.clear();
        srcNode.clear();

		string fileName = trainExpPath + exp[i] + ".txt";
        ifstream ifs;
        ifs.open(fileName);
		int startTime = getDatasetStartTime(fileName);
		HORAE_VAR horae_var = {startTime, 1, 1, 1600, 1600, 12, 4, 4, false, false};
		updateGroudTruth(fileName,0,startTime,1);
		updateGroudTruth(fileName,1,startTime,1);
		struct timeval insertAllStart, insertAllEnd;
        gettimeofday(&insertAllStart, NULL);
		horaeParallelInsert(horae_var, fileName);
		gettimeofday(&insertAllEnd, NULL);
        long long insertAllPara = (insertAllEnd.tv_sec - insertAllStart.tv_sec) * 1000000LL + (insertAllEnd.tv_usec - insertAllStart.tv_usec);
        ofsUpdateTime<<insertAllPara<<endl;
        ofsMemory<<memoryAllUse*1.0/1024/1024<<endl;
		memoryAllUse = 0;
		memoryMatrix = 0;
		// return;

		struct timeval queryStart, queryEnd;
        int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
		// edge test
        long long querySum = 0;
        double areEdge = 0;
        long long aaeEdge = 0;
        ifstream testEdge; testEdge.open(testExpPath + exp[i] + testEdgeSuf);
        int numEdge = 0;
		uint32_t src,dst;
		while(!testEdge.eof()){
			testEdge>>src>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testEdge.fail())
				break;
			
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);
		
			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}

			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleEdgeQueryPara(src,dst,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);

			querySum+=(queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areEdge+=abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
			aaeEdge += abs(weightEstimate-weightEdgeReal);
			numEdge++;
			// if(numEdge % 10 == 0) cout<<numEdge<<endl;
		}
		ofsAaeEdge << aaeEdge * 1.0 / numEdge << endl;
        ofsAreEdge << areEdge / numEdge<<endl;
        ofsTimeEdge << querySum * 1.0 / numEdge<<endl;

		//node test
		querySum = 0;
        double areNode = 0;
        long long aaeNode = 0;
        ifstream testNode; testNode.open(testExpPath + exp[i] + testNodeSuf);
        int numNode = 0;
		while(!testNode.eof()){
			testNode>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testNode.fail())
				break;
		
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);

			int weightDstReal;
			weightDstReal = getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleNodeQueryPara(dst,1,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			
			querySum += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNode+=abs(weightEstimate-weightDstReal)*1.0/weightDstReal;
			aaeNode += abs(weightEstimate-weightDstReal);
			numNode++;
		}
		ofsAaeNode << aaeNode * 1.0 / numNode << endl;
        ofsAreNode << areNode / numNode<<endl;
        ofsTimeNode << querySum * 1.0 / numNode<<endl;
	}
}
void testIrregularVar(string prefix){
	string trainVarPath = "synDataset/train/var/dataset_variance_";
    string testVarPath = "synDataset/test/var/dataset_variance_";
    string var[6] = {"600", "800", "1000", "1200", "1400", "1600"};
    string testEdgeSuf = "_edge_test.txt";
    string testNodeSuf = "_node_test.txt";
	string folder = "./resultSyn/var/";
	ofstream ofsUpdateTime;
    ofsUpdateTime.open(folder + prefix + "updateTime.txt");
    ofstream ofsMemory;
    ofsMemory.open(folder + prefix + "memory.txt");

    ofstream ofsAaeEdge;
    ofsAaeEdge.open(folder + prefix + "edgeAAE.txt");
    ofstream ofsAreEdge;
    ofsAreEdge.open(folder + prefix + "edgeARE.txt");
    ofstream ofsTimeEdge;
    ofsTimeEdge.open(folder + prefix + "edgeTime.txt");

    ofstream ofsAaeNode;
    ofsAaeNode.open(folder + prefix + "nodeAAE.txt");
    ofstream ofsAreNode;
    ofsAreNode.open(folder + prefix + "nodeARE.txt");
    ofstream ofsTimeNode;
    ofsTimeNode.open(folder + prefix + "nodeTime.txt");
	for(int i = 0; i < 6; i++){
		//清空全局
        tn.clear();
        dstNode.clear();
        srcNode.clear();

		string fileName = trainVarPath + var[i] + ".txt";
        ifstream ifs;
        ifs.open(fileName);
		int startTime = getDatasetStartTime(fileName);
		HORAE_VAR horae_var = { startTime, 1, 1, 1600, 1600, 12, 4, 4, false, false};
		updateGroudTruth(fileName,0,startTime,1);
		updateGroudTruth(fileName,1,startTime,1);
		struct timeval insertAllStart, insertAllEnd;
        gettimeofday(&insertAllStart, NULL);
		horaeParallelInsert(horae_var, fileName);
		gettimeofday(&insertAllEnd, NULL);
        long long insertAllPara = (insertAllEnd.tv_sec - insertAllStart.tv_sec) * 1000000LL + (insertAllEnd.tv_usec - insertAllStart.tv_usec);
        ofsUpdateTime<<insertAllPara<<endl;
        ofsMemory<<memoryAllUse*1.0/1024/1024<<endl;
		memoryAllUse = 0;
		
		struct timeval queryStart, queryEnd;
        int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
		// edge test
        long long querySum = 0;
        double areEdge = 0;
        long long aaeEdge = 0;
        ifstream testEdge; testEdge.open(testVarPath + var[i] + testEdgeSuf);
        int numEdge = 0;
		uint32_t src,dst;
		while(!testEdge.eof()){
			testEdge>>src>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testEdge.fail())
				break;
			
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);
		
			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}

			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleEdgeQueryPara(src,dst,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);

			querySum+=(queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areEdge+=abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
			aaeEdge += abs(weightEstimate-weightEdgeReal);
			numEdge++;
		}
		ofsAaeEdge << aaeEdge * 1.0 / numEdge << endl;
        ofsAreEdge << areEdge / numEdge<<endl;
        ofsTimeEdge << querySum * 1.0 / numEdge<<endl;

		//node test
		querySum = 0;
        double areNode = 0;
        long long aaeNode = 0;
        ifstream testNode; testNode.open(testVarPath + var[i] + testNodeSuf);
        int numNode = 0;
		while(!testNode.eof()){
			testNode>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testNode.fail())
				break;
		
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);

			int weightDstReal;
			weightDstReal = getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleNodeQueryPara(dst,1,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			
			querySum += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNode+=abs(weightEstimate-weightDstReal)*1.0/weightDstReal;
			aaeNode += abs(weightEstimate-weightDstReal);
			numNode++;
		}
		ofsAaeNode << aaeNode * 1.0 / numNode << endl;
        ofsAreNode << areNode / numNode<<endl;
        ofsTimeNode << querySum * 1.0 / numNode<<endl;
	}
}

void deleteOp(string fileName, int timeStart){
	ifstream ifs;
	ifs.open(fileName);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << fileName << endl;
		return;
	}
	int64_t s, d;
	weight_type w;
	time_type t;
	int datanum = 0;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		horae_parallel->deleteItem(s, d, w, t);
		datanum++;
	}
	ifs.close();
}

void deletePart(string fileName, string datasetName, int timeStart, HORAE_VAR& horae_var, string prefix){
	string path5 = "./deletePart/" + datasetName + "5.txt";
    string path95 = "./deletePart/" + datasetName + "95.txt";
	horaeParallelInsert(horae_var, fileName);
	// updateGroudTruth(path95, 0, timeStart, 1);
	// updateGroudTruth(path95, 1, timeStart, 1);
	ofstream ofsDeleteTime;
	ofsDeleteTime.open("./deletePart/result/" + datasetName + prefix + "DeleteTime.txt");
	struct timeval deleteStart, deleteEnd;
	long long sumTime = 0;
	gettimeofday(&deleteStart, NULL);
	deleteOp(path5, timeStart);
	gettimeofday(&deleteEnd, NULL);
	sumTime += (deleteEnd.tv_sec - deleteStart.tv_sec) * 1000000LL + (deleteEnd.tv_usec - deleteStart.tv_usec);
	ofsDeleteTime << sumTime << endl;
}

void nodeQueryTest(string nodeSrcName, string nodeDstName, string datasetName, int timeStart, string prefix, string outputFolder){
	int Lkinds = 7;
	int rangeSelect[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	struct timeval queryStart, queryEnd;
	string output = outputFolder + prefix;
    ofstream ofsSrcAre, ofsSrcAae, ofsDstAre, ofsDstAae, ofsSrcTime, ofsDstTime;
    ofsSrcAae.open(output + datasetName + "SrcAae.txt");
    ofsSrcAre.open(output + datasetName + "SrcAre.txt");
	ofsSrcTime.open(output + datasetName + "SrcTime.txt");
    ofsDstAae.open(output + datasetName + "DstAae.txt");
    ofsDstAre.open(output + datasetName + "DstAre.txt");
	ofsDstTime.open(output + datasetName + "DstTime.txt");
	for(int i = 0; i < Lkinds; i++){
		string curNodeSrcName = "", curNodeDstName = "";
		curNodeSrcName = nodeSrcName + to_string(rangeSelect[i]) + "src.txt";
		curNodeDstName = nodeDstName + to_string(rangeSelect[i]) + "dst.txt";
		double areNodeSrc = 0,areNodeDst = 0;
		long long aaeNodeSrc = 0, aaeNodeDst = 0;
		int numNodeSrc = 0, numNodeDst = 0;
		long long sumSrcQuery = 0;
		long long sumDstQuery = 0;
		uint32_t src,dst;
		ifstream nodeSrc,nodeDst;
        nodeSrc.open(curNodeSrcName);
        nodeDst.open(curNodeDstName);
		while(!nodeSrc.eof())
		{
			nodeSrc>>src>>testTimeStartPre>>testTimeEndPre;
			if(nodeSrc.fail())
				break;
			testTimeStart = ceil((double)(testTimeStartPre - timeStart) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - timeStart) / (double)1);

			
			int weightSrcReal;
			weightSrcReal= getNodeRealValue(src,testTimeStart,testTimeEnd,0);
			if(weightSrcReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleNodeQueryPara(src,0,testTimeStart,testTimeEnd);//待确定
			gettimeofday(&queryEnd, NULL);
			sumSrcQuery += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNodeSrc += abs(weightEstimate-weightSrcReal)*1.0/weightSrcReal;
			aaeNodeSrc += abs(weightEstimate-weightSrcReal);
			numNodeSrc++;
		}
		nodeSrc.close();
		while(!nodeDst.eof())
		{
			nodeDst>>dst>>testTimeStartPre>>testTimeEndPre;
			if(nodeDst.fail())
				break;
		
			testTimeStart = ceil((double)(testTimeStartPre - timeStart) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - timeStart) / (double)1);

			int weightDstReal;
			weightDstReal= getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleNodeQueryPara(dst,1,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			sumDstQuery += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNodeDst+=abs(weightEstimate-weightDstReal)*1.0/weightDstReal;
			aaeNodeDst += abs(weightEstimate-weightDstReal);
			numNodeDst++;
		}
		nodeDst.close();
		ofsSrcAae << aaeNodeSrc * 1.0 / numNodeSrc << endl;
        ofsSrcAre << areNodeSrc / numNodeSrc << endl;
		ofsSrcTime << sumSrcQuery * 1.0 / numNodeSrc<<endl;
        ofsDstAae << aaeNodeDst * 1.0 / numNodeDst << endl;
        ofsDstAre << areNodeDst / numNodeDst << endl;
		ofsDstTime << sumDstQuery * 1.0 / numNodeDst<<endl;
	}
}

void edgeQueryTest(string edgeName, string datasetName, int timeStart, string prefix, string outputFolder){
	int Lkinds = 7;
	int rangeSelect[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	struct timeval queryStart, queryEnd;
	string folder = outputFolder + prefix;
    ofstream ofsEdgeAre, ofsEdgeAae, ofsEdgeQuery;
    ofsEdgeAae.open(folder + datasetName + "EdgeAae.txt");
    ofsEdgeAre.open(folder + datasetName + "EdgeAre.txt");
	ofsEdgeQuery.open(folder + datasetName + "EdgeTime.txt");
	for(int i = 0; i < Lkinds; i++){
		string curEdgeName = "";
        curEdgeName = edgeName + to_string(rangeSelect[i]) + "edge.txt";
        double areEdge = 0;
        long long aaeEdge = 0;
        int numEdge = 0;
		long long sumQuery = 0;
		uint32_t src,dst;
		ifstream edgeRead;
		edgeRead.open(curEdgeName);
		while(!edgeRead.eof())
		{
			edgeRead>>src>>dst>>testTimeStartPre>>testTimeEndPre;
			if(edgeRead.fail())
				break;
			
			testTimeStart = ceil((double)(testTimeStartPre - timeStart) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - timeStart) / (double)1);
			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = simpleEdgeQueryPara(src,dst,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			sumQuery+=(queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areEdge += abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
			aaeEdge += abs(weightEstimate-weightEdgeReal);
			numEdge++;
		}
		ofsEdgeAae << aaeEdge * 1.0 / numEdge << endl;
        ofsEdgeAre << areEdge / numEdge << endl;
		ofsEdgeQuery<< sumQuery * 1.0 / numEdge<<endl;
	}
}
#endif // #ifndef QUERYFUNCTION_H