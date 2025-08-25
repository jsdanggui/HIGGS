#ifndef _UTILS_H
#define _UTILS_H
#include "tcm.h"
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
#include <map>
#include <sys/types.h>
#include <unistd.h> 
using namespace std;

static tcm* pgssTcm;
static string testPrefix = "../../dataset/testSet/Lkml/";
static string resultPrefix = "../build/result/";

struct testNode
{
    ui time;
    ui weight;
    testNode(ui t,ui w):time(t),weight(w){}
};
static map<pair<string,string>,vector<testNode>>tn;
static map<string,vector<testNode>>srcNode;
static map<string,vector<testNode>>dstNode;

ui getDatasetStartTime(string datasetPath) {
	ifstream ifs;
	ifs.open(datasetPath);
	if(!ifs.is_open()) {
		cout << "Open dataset error! Path = " << datasetPath << endl;
		return -1;
	}
	ui s, d, startTime;
	ui w;
	ifs >> s >> d >> w >> startTime;
	ifs.close();
	if(startTime > 0) 
		return startTime - 1;
	else
		return -1;
}

void updateGroudTruth(string fileName, int type, ui timeStart)
{
	ifstream ifs;
	ifs.open(fileName);
	string src,dst;
    ui weight,time;
	ui timePeriod;
	if(type == 0)
	{
		while(!ifs.eof())
		{
			ifs>>src>>dst>>weight>>time;
			if(ifs.fail())
			{
				break;
			}
			timePeriod = time- timeStart;
			pair<string, string>pr = make_pair(src, dst);
			int vSize = tn[pr].size();
			if(vSize != 0)
			{
				if(tn[pr][vSize-1].time == timePeriod)
				{
					tn[pr][vSize-1].weight += weight;
				}
				else
				{
					testNode temp(timePeriod, tn[pr][vSize-1].weight + weight);
					tn[pr].push_back(temp);
				}
			}
			else
			{
				testNode temp(timePeriod, weight);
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
			
			timePeriod = time- timeStart;
			int srcSize = srcNode[src].size();
			int dstSize = dstNode[dst].size();
			if(srcSize != 0)
			{
				if(srcNode[src][srcSize-1].time == timePeriod)
				{
					srcNode[src][srcSize-1].weight += weight;
				}
				else
				{
					testNode temp(timePeriod, srcNode[src][srcSize-1].weight + weight);
					srcNode[src].push_back(temp);
				}
			}
			else
			{
				testNode temp(timePeriod, weight);
				srcNode[src].push_back(temp);
			}

            if(dstSize != 0)
			{
				if(dstNode[dst][dstSize-1].time == timePeriod)
				{
					dstNode[dst][dstSize-1].weight += weight;
				}
				else
				{
					testNode temp(timePeriod, dstNode[dst][dstSize-1].weight + weight);
					dstNode[dst].push_back(temp);
				}
			}
			else
			{
				testNode temp(timePeriod, weight);
				dstNode[dst].push_back(temp);
			}
		}
	}
	ifs.close();
}

int getEdgeRealValue(string s,string d,int timeStart,int timeEnd)
{
	pair<string, string>pr = make_pair(s,d);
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

int getNodeRealValue(string s,int timeStart,int timeEnd,int type)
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

int pgssInsert(ui startTime, ui width, ui depth, ui sketchNum, ui way, ui layer, ui bucketWidth, string filename, string datasetName) {
    ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << filename << endl;
		return -1;
	}
    string s, d;
    ui w, t;
    ui dataNum = 0;
    ofstream updateTimeCal;
    string updateTimePath = resultPrefix + datasetName  + "updateTime.txt";
    updateTimeCal.open(updateTimePath);
    struct timeval insertAllStart, insertAllEnd;
    gettimeofday(&insertAllStart, NULL);
    pgssTcm = new tcm(width, depth, sketchNum, layer, bucketWidth, way);
    while(!ifs.eof())
    {
        ifs >> s >> d >> w >> t;
        if(ifs.fail())
			break;
        ui tt = t - startTime;
        pgssTcm->insert(s, d, w, tt);
        dataNum++;
    }
    ifs.close();
    gettimeofday(&insertAllEnd, NULL);
    long long insertAllPara = (insertAllEnd.tv_sec - insertAllStart.tv_sec) * 1000000LL + (insertAllEnd.tv_usec - insertAllStart.tv_usec);//us
    updateTimeCal<<insertAllPara<<"us"<<endl;
	ofstream memoryCal;
    string memoryCalPath = resultPrefix + datasetName  + "memory.txt";
	memoryCal.open(memoryCalPath);
	memoryCal<<bucket::getMemory()<<"MB"<<endl;
}

int pgssEdgeQuery(ui kinds, ui* range, string datasetName, ui startTime)
{
    ofstream areEdgeOut, aaeEdgeOut, queryTimeEdgeOut;
    string commonPrefix = resultPrefix + datasetName;
    string areEdgeFile = commonPrefix + "AreEdge.txt";
    areEdgeOut.open(areEdgeFile);
    string aaeEdgeFile = commonPrefix + "AaeEdge.txt";
    aaeEdgeOut.open(aaeEdgeFile);
    string queryTimeEdgeFile = commonPrefix + "QueryTimeEdge.txt";
    queryTimeEdgeOut.open(queryTimeEdgeFile);
    for(ui i = 0; i < kinds; i++)
    {
        string testDatasetName = testPrefix + to_string(range[i]) + "edge.txt";
        double areEdge = 0;
        long long aaeEdge = 0;
        int numEdge = 0;
        struct timeval queryOneStartEdge, queryOneEndEdge;
        long long sumOneQueryEdge = 0;
        ui testTimeStart, testTimeEnd;
        string src,dst;
        ifstream edgeRead;
        edgeRead.open(testDatasetName);
        while(!edgeRead.eof())
		{
            edgeRead>>src>>dst>>testTimeStart>>testTimeEnd;
            if(edgeRead.fail())
				break;
            testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;
            long long weightEdgeReal;
            weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
            if(weightEdgeReal == 0)
            {
                continue;
            }
            gettimeofday(&queryOneStartEdge, NULL);
            long long weightEstimate = pgssTcm->edgeQuery(src, dst, testTimeStart, testTimeEnd);
            gettimeofday(&queryOneEndEdge, NULL);
            sumOneQueryEdge+=(queryOneEndEdge.tv_sec - queryOneStartEdge.tv_sec) * 1000000LL + (queryOneEndEdge.tv_usec - queryOneStartEdge.tv_usec);
            areEdge += abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
            aaeEdge += abs(weightEstimate-weightEdgeReal);
            numEdge++;
        }
        queryTimeEdgeOut<<sumOneQueryEdge*1.0/numEdge<<endl;
        areEdgeOut<<areEdge/numEdge<<endl;
        aaeEdgeOut<<aaeEdge*1.0/numEdge<<endl;
    }
	return 0;
}


int pgssNodeQuery(ui kinds, ui* range, string datasetName, ui startTime)
{
    ofstream areSrcOut, aaeSrcOut, areDstOut, aaeDstOut, queryTimeSrcOut, queryTimeDstOut;
    string commonPrefix = resultPrefix + datasetName;
    string areSrcFile = commonPrefix + "AreSrc.txt";
    areSrcOut.open(areSrcFile);
    string aaeSrcFile = commonPrefix + "AaeSrc.txt";
    aaeSrcOut.open(aaeSrcFile);
    string areDstFile = commonPrefix + "AreDst.txt";
    areDstOut.open(areDstFile);
    string aaeDstFile = commonPrefix + "AaeDst.txt";
    aaeDstOut.open(aaeDstFile);
    string queryTimeSrcFile = commonPrefix + "QueryTimeSrc.txt";
    queryTimeSrcOut.open(queryTimeSrcFile);
    string queryTimeDstFile = commonPrefix + "QueryTimeDst.txt";
    queryTimeDstOut.open(queryTimeDstFile);

    for(ui i = 0; i < kinds; i++)
    {
        string testDatasetSrcName = testPrefix + to_string(range[i]) + "src.txt";
        string testDatasetDstName = testPrefix + to_string(range[i]) + "dst.txt";
        double areNodeSrc=0,areNodeDst =0;
		long long aaeNodeSrc = 0, aaeNodeDst = 0;
		int numNodeSrc=0, numNodeDst =0;
		struct timeval queryOneStartNodeSrc, queryOneEndNodeSrc;
		struct timeval queryOneStartNodeDst, queryOneEndNodeDst;
		long long sumOneQueryNodeSrc = 0;
		long long sumOneQueryNodeDst = 0;
        string src,dst;
        ifstream nodeSrc,nodeDst;
        nodeSrc.open(testDatasetSrcName);
        nodeDst.open(testDatasetDstName);
        ui testTimeStart, testTimeEnd;
        while(!nodeSrc.eof())
        {
            nodeSrc>>src>>testTimeStart>>testTimeEnd;
            if(nodeSrc.fail())
				break;
            testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;
            long long weightSrcReal;
            weightSrcReal= getNodeRealValue(src,testTimeStart,testTimeEnd,0);
            if(weightSrcReal == 0)
            {
                continue;
            }
            gettimeofday(&queryOneStartNodeSrc, NULL);
            long long weightEstimate = pgssTcm->nodeQuery(src, testTimeStart, testTimeEnd, 0);
            gettimeofday(&queryOneEndNodeSrc, NULL);
            sumOneQueryNodeSrc+=(queryOneEndNodeSrc.tv_sec - queryOneStartNodeSrc.tv_sec) * 1000000LL + (queryOneEndNodeSrc.tv_usec - queryOneStartNodeSrc.tv_usec);
            areNodeSrc+=abs(weightEstimate-weightSrcReal)*1.0/weightSrcReal;
            aaeNodeSrc += abs(weightEstimate-weightSrcReal);
            numNodeSrc++;
        }
        nodeSrc.close();
        while(!nodeDst.eof())
        {
            nodeDst>>dst>>testTimeStart>>testTimeEnd;
            if(nodeDst.fail())
				break;
            testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;
            long long weightDstReal;
            weightDstReal= getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
            if(weightDstReal == 0)
            {
                continue;
            }
            gettimeofday(&queryOneStartNodeDst, NULL);
            long long weightEstimate = pgssTcm->nodeQuery(dst, testTimeStart, testTimeEnd, 1);
            gettimeofday(&queryOneEndNodeDst, NULL);
            sumOneQueryNodeDst += (queryOneEndNodeDst.tv_sec - queryOneStartNodeDst.tv_sec) * 1000000LL + (queryOneEndNodeDst.tv_usec - queryOneStartNodeDst.tv_usec);
            areNodeDst += abs(weightEstimate- weightDstReal)*1.0/weightDstReal;
            aaeNodeDst += abs(weightEstimate-weightDstReal);
            numNodeDst++;
        }
        nodeDst.close();
        queryTimeSrcOut<<sumOneQueryNodeSrc*1.0/numNodeSrc<<endl;
        areSrcOut<<areNodeSrc/numNodeSrc<<endl;
        aaeSrcOut<<aaeNodeSrc*1.0/numNodeSrc<<endl;
        queryTimeDstOut<<sumOneQueryNodeDst*1.0/numNodeDst<<endl;
        areDstOut<<areNodeDst/numNodeDst<<endl;
        aaeDstOut<<aaeNodeDst*1.0/numNodeDst<<endl;
    }
}

void subgraphQuery(string datasetName, int startTime)
{
	int gran = 50;
	int n = 7;
	int graphNum = 100;
	string outputFileAAE= "./subgraphQuery/result/" + datasetName + "/aae.txt";
	string outputFileARE= "./subgraphQuery/result/" + datasetName + "/are.txt";
	string outputFileQuery= "./subgraphQuery/result/" + datasetName + "/query.txt";
	ofstream ofsAae;
	ofsAae.open(outputFileAAE);
	ofstream ofsAre;
	ofsAre.open(outputFileARE);
	ofstream ofsQuery;
	ofsQuery.open(outputFileQuery);
	for(int i = 0; i < n; i++)
	{
		int edgeNum = gran * (i + 1);
		string inputFileName = "./subgraphQuery/subgraphData/" + datasetName + "/" + to_string(edgeNum) + "edges.txt";
		ifstream ifs;
		ifs.open(inputFileName);
		int testTimeStartPre, testTimeEndPre, testTimeStart, testTimeEnd;
		string src, dst;
		double areGraph = 0, aaeGraph = 0;
		long long sumTimeGraph = 0;
		while(!ifs.eof())
		{
			ifs>>testTimeStartPre>>testTimeEndPre;
			if(ifs.fail())
				break;
			testTimeStart = testTimeStartPre - startTime;
            testTimeEnd = testTimeEndPre - startTime;

			int weightEdgeReal = 0;
			int weightEstimate = 0;
			struct timeval queryGraphStart, queryGraphEnd;
			for(int j = 0; j < edgeNum; j++)
			{
				ifs>>src>>dst;
				weightEdgeReal += getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
				gettimeofday(&queryGraphStart, NULL);
				weightEstimate += pgssTcm->edgeQuery(src, dst, testTimeStart, testTimeEnd);
				gettimeofday(&queryGraphEnd, NULL);
				sumTimeGraph += (queryGraphEnd.tv_sec - queryGraphStart.tv_sec) * 1000000LL + (queryGraphEnd.tv_usec - queryGraphStart.tv_usec);
			}
			areGraph += abs(weightEstimate - weightEdgeReal)*1.0/weightEdgeReal;
			aaeGraph += abs(weightEstimate - weightEdgeReal);
		}
		ofsAae<<aaeGraph / graphNum<<endl;
		ofsAre<<areGraph / graphNum<<endl;
		ofsQuery<<sumTimeGraph * 1.0 / graphNum<<endl;
	}
}


void pathQuery(string datasetName, int startTime)
{
	int gran = 1;
	int n = 7;
	int pathNum = 1000;
	string outputFileAae= "./pathQuery/result/" + datasetName + "/aae.txt";
	string outputFileAre= "./pathQuery/result/" + datasetName + "/are.txt";
	string outputFileQuery= "./pathQuery/result/" + datasetName + "/query.txt";
	ofstream ofsAae;
	ofsAae.open(outputFileAae);
	ofstream ofsAre;
	ofsAre.open(outputFileAre);
	ofstream ofsQuery;
	ofsQuery.open(outputFileQuery);
	for(int i = 0; i < n; i++)
	{
		int hopNum = gran * (i + 1);
		string inputFileName = "./pathQuery/pathData/" + datasetName + "/" + to_string(hopNum) + "hops.txt";
		ifstream ifs;
		ifs.open(inputFileName);
		int testTimeStartPre, testTimeEndPre, testTimeStart, testTimeEnd;
		string src, dst;
		double areGraph = 0, aaeGraph = 0;
		long long sumTimeGraph = 0;
		while(!ifs.eof())
		{
			ifs>>testTimeStartPre>>testTimeEndPre;
			if(ifs.fail())
				break;
			testTimeStart = testTimeStartPre - startTime;
            testTimeEnd = testTimeEndPre - startTime;

			int weightEdgeReal = 0;
			int weightEstimate = 0;
			struct timeval queryGraphStart, queryGraphEnd;
			for(int j = 0; j < hopNum; j++)
			{
				ifs>>src>>dst;
				weightEdgeReal += getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
				gettimeofday(&queryGraphStart, NULL);
				weightEstimate += pgssTcm->edgeQuery(src, dst, testTimeStart, testTimeEnd);
				gettimeofday(&queryGraphEnd, NULL);
				sumTimeGraph += (queryGraphEnd.tv_sec - queryGraphStart.tv_sec) * 1000000LL + (queryGraphEnd.tv_usec - queryGraphStart.tv_usec);
			}
			areGraph += abs(weightEstimate - weightEdgeReal)*1.0/weightEdgeReal;
			aaeGraph += abs(weightEstimate - weightEdgeReal);
		}
		ofsAae<<aaeGraph / pathNum<<endl;
		ofsAre<<areGraph / pathNum<<endl;
		ofsQuery<<sumTimeGraph * 1.0 / pathNum<<endl;
	}
}
void testIrregularExp(){
	string trainExpPath = "synDataset/train/ex/dataset_a_";
    string testExpPath = "synDataset/test/ex/dataset_a_";
    string exp[6] = {"1.5", "1.8", "2.1", "2.4", "2.7", "3.0"};
    string testEdgeSuf = "_edge_test.txt";
    string testNodeSuf = "_node_test.txt";
	string folder = "./resultSyn/ex/";
	ofstream ofsUpdateTime;
    ofsUpdateTime.open(folder + "updateTime.txt");
    ofstream ofsMemory;
    ofsMemory.open(folder + "memory.txt");

    ofstream ofsAaeEdge;
    ofsAaeEdge.open(folder + "edgeAAE.txt");
    ofstream ofsAreEdge;
    ofsAreEdge.open(folder + "edgeARE.txt");
    ofstream ofsTimeEdge;
    ofsTimeEdge.open(folder + "edgeTime.txt");

    ofstream ofsAaeNode;
    ofsAaeNode.open(folder + "nodeAAE.txt");
    ofstream ofsAreNode;
    ofsAreNode.open(folder + "nodeARE.txt");
    ofstream ofsTimeNode;
    ofsTimeNode.open(folder + "nodeTime.txt");
	for(int i = 0; i < 6; i++){
		//清空全局
        tn.clear();
        dstNode.clear();
        srcNode.clear();

		string fileName = trainExpPath + exp[i] + ".txt";
        ifstream ifs;
        ifs.open(fileName);
		int startTime = getDatasetStartTime(fileName);
		updateGroudTruth(fileName, 0, startTime);
		updateGroudTruth(fileName, 1, startTime);
		struct timeval insertAllStart, insertAllEnd;
        gettimeofday(&insertAllStart, NULL);
		pgssInsert(startTime, 364, 364, 7, 2, 29, 10, fileName, "synDataset");
		gettimeofday(&insertAllEnd, NULL);
        long long insertAllPara = (insertAllEnd.tv_sec - insertAllStart.tv_sec) * 1000000LL + (insertAllEnd.tv_usec - insertAllStart.tv_usec);
        ofsUpdateTime<<insertAllPara<<endl;
        ofsMemory<<bucket::getMemory()<<endl;
		bucket::memoryCost = 0;
		
		struct timeval queryStart, queryEnd;
        ui testTimeStart, testTimeEnd;
		// edge test
        long long querySum = 0;
        double areEdge = 0;
        long long aaeEdge = 0;
        ifstream testEdge; testEdge.open(testExpPath + exp[i] + testEdgeSuf);
        int numEdge = 0;
		string src,dst;
		while(!testEdge.eof()){
			testEdge>>src>>dst>>testTimeStart>>testTimeEnd;
			if(testEdge.fail())
				break;
			
			testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;

			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}

			gettimeofday(&queryStart, NULL);
			int weightEstimate = pgssTcm->edgeQuery(src, dst, testTimeStart, testTimeEnd);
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
        ifstream testNode; testNode.open(testExpPath + exp[i] + testNodeSuf);
        int numNode = 0;
		while(!testNode.eof()){
			testNode>>dst>>testTimeStart>>testTimeEnd;
			if(testNode.fail())
				break;
		
			testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;

			int weightDstReal;
			weightDstReal = getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = pgssTcm->nodeQuery(dst, testTimeStart, testTimeEnd, 1);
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

void testIrregularVar(){
	string trainVarPath = "synDataset/train/var/dataset_variance_";
    string testVarPath = "synDataset/test/var/dataset_variance_";
    string var[6] = {"600", "800", "1000", "1200", "1400", "1600"};
    string testEdgeSuf = "_edge_test.txt";
    string testNodeSuf = "_node_test.txt";
	string folder = "./resultSyn/var/";
	ofstream ofsUpdateTime;
    ofsUpdateTime.open(folder + "updateTime.txt");
    ofstream ofsMemory;
    ofsMemory.open(folder + "memory.txt");

    ofstream ofsAaeEdge;
    ofsAaeEdge.open(folder + "edgeAAE.txt");
    ofstream ofsAreEdge;
    ofsAreEdge.open(folder + "edgeARE.txt");
    ofstream ofsTimeEdge;
    ofsTimeEdge.open(folder + "edgeTime.txt");

    ofstream ofsAaeNode;
    ofsAaeNode.open(folder + "nodeAAE.txt");
    ofstream ofsAreNode;
    ofsAreNode.open(folder + "nodeARE.txt");
    ofstream ofsTimeNode;
    ofsTimeNode.open(folder + "nodeTime.txt");
	for(int i = 0; i < 6; i++){
		//清空全局
        tn.clear();
        dstNode.clear();
        srcNode.clear();

		string fileName = trainVarPath + var[i] + ".txt";
        ifstream ifs;
        ifs.open(fileName);
		int startTime = getDatasetStartTime(fileName);
		updateGroudTruth(fileName, 0, startTime);
		updateGroudTruth(fileName, 1, startTime);
		struct timeval insertAllStart, insertAllEnd;
        gettimeofday(&insertAllStart, NULL);
		pgssInsert(startTime, 364, 364, 7, 2, 29, 10, fileName, "synDataset");
		gettimeofday(&insertAllEnd, NULL);
        long long insertAllPara = (insertAllEnd.tv_sec - insertAllStart.tv_sec) * 1000000LL + (insertAllEnd.tv_usec - insertAllStart.tv_usec);
        ofsUpdateTime<<insertAllPara<<endl;
        ofsMemory<<bucket::getMemory()<<endl;
		bucket::memoryCost = 0;
		
		struct timeval queryStart, queryEnd;
        ui testTimeStart, testTimeEnd;
		// edge test
        long long querySum = 0;
        double areEdge = 0;
        long long aaeEdge = 0;
        ifstream testEdge; testEdge.open(testVarPath + var[i] + testEdgeSuf);
        int numEdge = 0;
		string src,dst;
		while(!testEdge.eof()){
			testEdge>>src>>dst>>testTimeStart>>testTimeEnd;
			if(testEdge.fail())
				break;
			
			testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;

			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}

			gettimeofday(&queryStart, NULL);
			int weightEstimate = pgssTcm->edgeQuery(src, dst, testTimeStart, testTimeEnd);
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
			testNode>>dst>>testTimeStart>>testTimeEnd;
			if(testNode.fail())
				break;
		
			testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;

			int weightDstReal;
			weightDstReal = getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = pgssTcm->nodeQuery(dst, testTimeStart, testTimeEnd, 1);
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

void deleteOp(string fileName, int startTime){
	ifstream ifs;
	ifs.open(fileName);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << fileName << endl;
		return;
	}
	string s, d;
    ui w, t;
	ui dataNum = 0;
	while(!ifs.eof())
    {
        ifs >> s >> d >> w >> t;
        if(ifs.fail())
			break;
        ui tt = t - startTime;
        pgssTcm->insert(s, d, -1 * w, tt);
        dataNum++;
    }
    ifs.close();
}

void deletePart(string fileName, string datasetName, int startTime, int width, int depth, int sketchNum, int way, int layer, int bucketWidth){
	string path5 = "./deletePart/" + datasetName + "5.txt";
    string path95 = "./deletePart/" + datasetName + "95.txt";
	// updateGroudTruth(path95, 0, startTime);
	// updateGroudTruth(path95, 1, startTime);
	pgssInsert(startTime, width, depth, sketchNum, way, layer, bucketWidth, fileName, datasetName);
	ofstream ofsDeleteTime;
	ofsDeleteTime.open("./deletePart/result/" + datasetName + "DeleteTime.txt");
	struct timeval deleteStart, deleteEnd;
	long long sumTime = 0;
	gettimeofday(&deleteStart, NULL);
	deleteOp(path5, startTime);
	gettimeofday(&deleteEnd, NULL);
	sumTime += (deleteEnd.tv_sec - deleteStart.tv_sec) * 1000000LL + (deleteEnd.tv_usec - deleteStart.tv_usec);
	ofsDeleteTime << sumTime << endl;
}

void nodeQueryTest(string datasetName, int startTime){
	int Lkinds = 7;
	int range[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	string folder = "./deletePart/result/";
    ofstream ofsSrcAre, ofsSrcAae, ofsDstAre, ofsDstAae;
    ofsSrcAae.open(folder + datasetName + "SrcAae.txt");
    ofsSrcAre.open(folder + datasetName + "SrcAre.txt");
    ofsDstAae.open(folder + datasetName + "DstAae.txt");
    ofsDstAre.open(folder + datasetName + "DstAre.txt");
	for(int i = 0; i < Lkinds; i++){
		string testDatasetSrcName = testPrefix + datasetName + "/" + to_string(range[i]) + "src" + datasetName + ".txt";
        string testDatasetDstName = testPrefix + datasetName + "/" + to_string(range[i]) + "dst" + datasetName + ".txt";
		double areNodeSrc=0,areNodeDst =0;
		long long aaeNodeSrc = 0, aaeNodeDst = 0;
		int numNodeSrc=0, numNodeDst =0;
        string src,dst;
        ifstream nodeSrc,nodeDst;
        nodeSrc.open(testDatasetSrcName);
        nodeDst.open(testDatasetDstName);
        ui testTimeStart, testTimeEnd;
        while(!nodeSrc.eof())
        {
            nodeSrc>>src>>testTimeStart>>testTimeEnd;
            if(nodeSrc.fail())
				break;
            testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;
            long long weightSrcReal;
            weightSrcReal= getNodeRealValue(src,testTimeStart,testTimeEnd,0);
            if(weightSrcReal == 0)
            {
                continue;
            }
            // gettimeofday(&queryOneStartNodeSrc, NULL);
            long long weightEstimate = pgssTcm->nodeQuery(src, testTimeStart, testTimeEnd, 0);
            // gettimeofday(&queryOneEndNodeSrc, NULL);
            // sumOneQueryNodeSrc+=(queryOneEndNodeSrc.tv_sec - queryOneStartNodeSrc.tv_sec) * 1000000LL + (queryOneEndNodeSrc.tv_usec - queryOneStartNodeSrc.tv_usec);
            areNodeSrc += abs(weightEstimate-weightSrcReal)*1.0/weightSrcReal;
            aaeNodeSrc += abs(weightEstimate-weightSrcReal);
            numNodeSrc++;
        }
        nodeSrc.close();
        while(!nodeDst.eof())
        {
            nodeDst>>dst>>testTimeStart>>testTimeEnd;
            if(nodeDst.fail())
				break;
            testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;
            long long weightDstReal;
            weightDstReal= getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
            if(weightDstReal == 0)
            {
                continue;
            }
            // gettimeofday(&queryOneStartNodeDst, NULL);
            long long weightEstimate = pgssTcm->nodeQuery(dst, testTimeStart, testTimeEnd, 1);
            // gettimeofday(&queryOneEndNodeDst, NULL);
            // sumOneQueryNodeDst += (queryOneEndNodeDst.tv_sec - queryOneStartNodeDst.tv_sec) * 1000000LL + (queryOneEndNodeDst.tv_usec - queryOneStartNodeDst.tv_usec);
            areNodeDst += abs(weightEstimate- weightDstReal)*1.0/weightDstReal;
            aaeNodeDst += abs(weightEstimate-weightDstReal);
            numNodeDst++;
        }
        nodeDst.close();
		ofsSrcAae << aaeNodeSrc * 1.0 / numNodeSrc << endl;
        ofsSrcAre << areNodeSrc / numNodeSrc << endl;
        ofsDstAae << aaeNodeDst * 1.0 / numNodeDst << endl;
        ofsDstAre << areNodeDst / numNodeDst << endl;
	}
}

void edgeQueryTest(string datasetName, int startTime){
	int Lkinds = 7;
	int range[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	string folder = "./deletePart/result/";
    ofstream ofsEdgeAre, ofsEdgeAae;
    ofsEdgeAae.open(folder + datasetName + "EdgeAae.txt");
    ofsEdgeAre.open(folder + datasetName + "EdgeAre.txt");
	for(int i = 0; i < Lkinds; i++){
		string testDatasetName = testPrefix + datasetName + "/" + to_string(range[i]) + "edge" + datasetName + ".txt";
        double areEdge = 0;
        long long aaeEdge = 0;
        int numEdge = 0;
        ui testTimeStart, testTimeEnd;
        string src,dst;
        ifstream edgeRead;
        edgeRead.open(testDatasetName);
        while(!edgeRead.eof())
		{
            edgeRead>>src>>dst>>testTimeStart>>testTimeEnd;
            if(edgeRead.fail())
				break;
            testTimeStart = testTimeStart - startTime;
            testTimeEnd = testTimeEnd - startTime;

            long long weightEdgeReal;
            weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
            if(weightEdgeReal == 0)
            {
                continue;
            }
            long long weightEstimate = pgssTcm->edgeQuery(src, dst, testTimeStart, testTimeEnd);
            areEdge += abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
            aaeEdge += abs(weightEstimate-weightEdgeReal);
            numEdge++;
		}
		ofsEdgeAae << aaeEdge * 1.0 / numEdge << endl;
        ofsEdgeAre << areEdge / numEdge << endl;
	}
}
#endif