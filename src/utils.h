#ifndef _UTILS_H
#define _UTILS_H


#include <iostream>
#include <fstream>
#include <algorithm>
#include <sys/time.h>
#include <cmath>
#include <vector>
#include <stdlib.h>
#include <map>
#include "bsketch.h"
#include "DataManager.h"
#include <unordered_map>


static bsketch* bTree;
static int mainThreadReadNum = 0;

/*************************** update function declare *****************************/
int getDatasetStartTime(string datasetPath);
void insertParallel(int leafWidth, int leafFingerLength, string fileName, string outputDir, string datesetName, int datasetNum, int timeStart, int timeInterval);
void insertSequential(int leafWidth, int leafFingerLength, string fileName, string outputDir, string datesetName, int datasetNum, int timeStart, int timeInterval);
void nodeQuery(string inputDir, string outputDir, string datesetName, int timeStart, int timeInterval);
void edgeQuery(string inputDir, string outputDir, string datesetName, int timeStart, int timeInterval);
void subgraphQuery(string inputDir, string outputDir, string datesetName, int timeStart, int timeInterval);
void pathQuery(string inputDir, string outputDir, string datesetName, int timeStart, int timeInterval);


int getDatasetStartTime(string datasetPath) {
	ifstream ifs;
	ifs.open(datasetPath);
	if(!ifs.is_open()) {
		cout << "Open dataset error! Path = " << datasetPath << endl;
		return -1;
	}
	string s, d;
	string w;
	int startTime;
	ifs >> s >> d >> w >> startTime;
	ifs.close();
	return startTime;
}

void paraInsertOther(string file, int hasReadNum, int readLength, int timeStartP, bsketch* bTree, int whichLayer)
{
	ifstream ifs;
	ifs.open(file);
	if (!ifs.is_open()) {
		std::cout << "ERROR OCCUR!" << std::endl;
		return;
	}
	ifs.seekg(readLength);
	int localReadNum = hasReadNum;
	int flag =1;
	thread* child =NULL;
	while(!ifs.eof())
	{
		string srcP,dstP;
		int weightP,timeP;
		ifs >> srcP >> dstP >> weightP >> timeP;
		if(ifs.fail())
			break;
		while(localReadNum == mainThreadReadNum);
		int timePeriod = (timeP - timeStartP) / timeInterval;
		int layerSize = (int)pow(4, whichLayer);
		bTree->insertOtherLayerPara(srcP, dstP, weightP, timePeriod, whichLayer);

		localReadNum++;
		if((flag==1)&& bTree->timeStampNum[whichLayer] ==3)
		{
			flag =0;
			bTree->createLayer();
			int64_t length = ifs.tellg();
			bTree->insertOtherLayerPara(srcP, dstP, weightP, timePeriod, whichLayer+1);
			child = new thread(paraInsertOther, file, localReadNum, length, timeStartP, bTree, whichLayer+1);
		}
		
	}
	ifs.close();
	if(child!= NULL)
		child->join();
}


void insertParallel(int leafWidth, int leafFingerLength, string fileName, string outputDir, string datesetName, int timeStart, int timeInterval)
{
	bTree = new bsketch(leafWidth, leafFingerLength);
    string src, dst;
    int weight, time;
    int flag = 1;
    thread* child = NULL;
    struct timeval insertStart, insertEnd;
    ifstream ifs(fileName);
    if (!ifs.is_open()) {
		std::cout << "ERROR OCCUR!" << std::endl;
		return;
	}
    ofstream ofsMemory(outputDir + datesetName + "Memory.txt");
    ofstream ofsInsertTime(outputDir + datesetName + "InsertPara.txt");
    int timePeriod = 0, nums = 0;
    gettimeofday(&insertStart, NULL);
    while(!ifs.eof())
    {
        ifs>>src>>dst>>weight>>time;
        if(ifs.fail())
            break;

        timePeriod = (time- timeStart) / timeInterval;
        bTree->insertFirstLayer(src,dst,weight,timePeriod,nums);
        mainThreadReadNum++; 
        int matrixNumFirst = bTree->getMatrixFirst();
        if((flag==1) && matrixNumFirst == 4) 
        {
            flag = 0;
            bTree->createLayer();
            int64_t length = ifs.tellg();
            bTree->insertOtherLayerPara(src,dst,weight,timePeriod,1);
            child = new thread(paraInsertOther,fileName,mainThreadReadNum,length,timeStart,bTree,1);
        }
        bTree->correctTime(timePeriod);
        nums++; 
    }
    ifs.close();
    if(child!=NULL)
        child->join();
    gettimeofday(&insertEnd, NULL);
	lastTime = timePeriod;
    long long insertAllPara = (insertEnd.tv_sec - insertStart.tv_sec) * 1000000LL + (insertEnd.tv_usec - insertStart.tv_usec);//us
    ofsInsertTime<<nums * 1.0 * 1000000 / insertAllPara<<endl;
    ofsMemory<<bTree->getMemoryAll()<<endl;
}

void insertSequential(int leafWidth, int leafFingerLength, string fileName, string outputDir, string datesetName, int timeStart, int timeInterval)
{
	bTree = new bsketch(leafWidth, leafFingerLength);
    string src,dst;
    int weight,time;
    int timePeriod = 0, nums = 0;
    struct timeval insertStart, insertEnd;
    ifstream ifs(fileName);
    if (!ifs.is_open()) {
		std::cout << "ERROR OCCUR!" << std::endl;
	}
    ofstream ofsMemory(outputDir + datesetName + "MemorySeq.txt");
    ofstream ofsInsertTime(outputDir + datesetName + "InsertSeq.txt");
    gettimeofday(&insertStart, NULL);
    while(!ifs.eof())
    {
        ifs>>src>>dst>>weight>>time;
        if(ifs.fail())
            break;
        timePeriod = (time- timeStart)/timeInterval;
        bTree->insertFirstLayer(src,dst,weight,timePeriod,nums);
        int layerNow = bTree->getLayer();  
        int matrixNumFirst =  bTree->getMatrixFirst();
        if(matrixNumFirst == 3*(int)pow(4,layerNow)+1)    
        {
            bTree->createLayer();
            layerNow++;
        }
        for(int i = 1;i<=layerNow;i++)
        {
            bTree->insertOtherLayerPara(src,dst,weight,timePeriod,i);
        }
        bTree->correctTime(timePeriod); 
        nums++;
    }
    ifs.close();
    gettimeofday(&insertEnd, NULL);
	lastTime = timePeriod;
    long long insertAll = (insertEnd.tv_sec - insertStart.tv_sec) * 1000000LL + (insertEnd.tv_usec - insertStart.tv_usec);//us
    ofsInsertTime<<nums * 1.0 * 1000000 / insertAll<<endl;
    ofsMemory<<bTree->getMemoryAll()<<endl;
}

void nodeQuery(string inputDir, string outputDir, string datesetName, int timeStart, int timeInterval, int type)
{
	int timeLength = 10;
	int groups = 7;
	int layerNow = bTree->getLayer();
	int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	string outputSuffix = type == 0 ? "SRC" : "DST"; 
	string inputSuffix = type == 0 ? "src" : "dst"; 
	ofstream ofsQueryTime(outputDir + datesetName + "Query" + outputSuffix + ".txt");
	ofstream ofsAAE(outputDir + datesetName + "AAE" + outputSuffix + ".txt");
	ofstream ofsARE(outputDir + datesetName + "ARE" + outputSuffix + ".txt");
	for(int i = 0; i < groups; i++)
	{
		long long sumQuery = 0;
		double areNode = 0;
		long long aaeNode = 0;
		struct timeval queryStart, queryEnd;
        string curNodeName = inputDir + to_string(timeLength) + inputSuffix + ".txt";
        string src,dst;
        ifstream ifs;
        ifs.open(curNodeName);
        if (!ifs.is_open()) {
            std::cout << "ERROR OCCUR!" << std::endl;
            return;
	    }
        int nums = 0;
		while(!ifs.eof())
		{
			int** idIndex =  new int*[layerNow + 1];
			for(int i = 0; i < layerNow + 1; i++)
				idIndex[i] = new int[10];
			for(int i = 0; i < layerNow + 1; i++)
			{
				for(int j = 0; j < 10; j++)
				{
					idIndex[i][j] = 0;
				}
			}
			ifs>>src>>testTimeStartPre>>testTimeEndPre;
			if(ifs.fail())
				break;
			testTimeStart = (testTimeStartPre - timeStart) / timeInterval;
			testTimeEnd = (testTimeEndPre - timeStart) / timeInterval;
		
			int weightSrcReal;
			weightSrcReal= DataManager::getNodeRealValue(src, testTimeStart, testTimeEnd, type);
			if(weightSrcReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			bTree->getQueryId(testTimeStart, testTimeEnd, idIndex);
			int weightEstimate = 0;
			for(int i = 0; i < idIndex[0][0]; i++)
			{
				weightEstimate += bTree->nodeQueryFirst(src, idIndex[0][i+1], testTimeStart, testTimeEnd, type);
			}
			for(int i = 1; i <= layerNow; i++)
			{
				for(int j = 0; j < idIndex[i][0]; j++)
				{
					weightEstimate += bTree->nodeQueryOther(src, idIndex[i][j+1], i, type);
				}
			}
			gettimeofday(&queryEnd, NULL);
			sumQuery += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNode += abs(weightEstimate-weightSrcReal) * 1.0 / weightSrcReal;
			aaeNode += abs(weightEstimate-weightSrcReal);
			nums++;
			for(int i = 0; i < layerNow; i++)
			{
				delete[] idIndex[i];
			}
			delete[] idIndex;
		}
		ifs.close();
		ofsQueryTime << sumQuery * 1.0 / nums << endl;
        ofsARE << areNode / nums << endl;
        ofsAAE << aaeNode * 1.0 / nums << endl;
        timeLength *= 10;
	}
}

void edgeQuery(string inputDir, string outputDir, string datesetName, int timeStart, int timeInterval)
{
    int timeLength = 10;
    int groups = 7;
    int layerNow = bTree->getLayer();
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	string outputSuffix = "EDGE";
	string inputSuffix = "edge"; 
    ofstream ofsQueryTime(outputDir + datesetName + "Query" + outputSuffix + ".txt");
    ofstream ofsAAE(outputDir + datesetName + "AAE" + outputSuffix + ".txt");
    ofstream ofsARE(outputDir + datesetName + "ARE" + outputSuffix + ".txt");
    for(int j = 0; j < groups; j++)
    {
		long long sumQuery = 0;
		double areEdge = 0;
		long long aaeEdge = 0;
		struct timeval queryStart, queryEnd;
        string curEdgeName = inputDir + to_string(timeLength) + inputSuffix + ".txt";
        string src,dst;
        ifstream ifs;
        ifs.open(curEdgeName);
        if (!ifs.is_open()) {
            std::cout << "ERROR OCCUR!" << std::endl;
            return;
	    }
        int nums = 0;
        while(!ifs.eof())
        {
            int** idIndex =  new int*[layerNow + 1];
            for(int i = 0; i < layerNow + 1; i++)
                idIndex[i] = new int[10];
            for(int i = 0; i < layerNow + 1; i++)
            {
                for(int j = 0; j < 10; j++)
                {
                    idIndex[i][j] = 0;
                }
            }
            ifs>>src>>dst>>testTimeStartPre>>testTimeEndPre;
            if(ifs.fail())
                break;
            testTimeStart = (testTimeStartPre - timeStart) / timeInterval;
            testTimeEnd = (testTimeEndPre - timeStart) / timeInterval;
            int weightEdgeReal;
            weightEdgeReal= DataManager::getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
            if(weightEdgeReal == 0)
            {
                continue;
            }
            gettimeofday(&queryStart, NULL);
            bTree->getQueryId(testTimeStart,testTimeEnd,idIndex);
            int weightEstimate = 0;
            for(int i = 0; i < idIndex[0][0]; i++)
            {
                weightEstimate += bTree->edgeQueryFirst(src,dst,idIndex[0][i+1],testTimeStart,testTimeEnd);
            }
            for(int i = 1; i <= layerNow; i++)
            {
                for(int j = 0; j < idIndex[i][0]; j++)
                {
                    weightEstimate += bTree->edgeQueryOther(src,dst,idIndex[i][j+1],i);
                }
            }
            gettimeofday(&queryEnd, NULL);
            sumQuery += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
            areEdge += abs(weightEstimate - weightEdgeReal) * 1.0 / weightEdgeReal;
            aaeEdge += abs(weightEstimate - weightEdgeReal);
            nums++;
            for(int i = 0; i < layerNow; i++)
            {
                delete[] idIndex[i];
            }
            delete[] idIndex;
        }
        ifs.close();
        ofsQueryTime << sumQuery * 1.0 / nums << endl;
        ofsARE << areEdge / nums << endl;
        ofsAAE << aaeEdge * 1.0 / nums << endl;
        timeLength *= 10;
    }
}

void subgraphQuery(string inputDir, string outputDir, string datasetName, int timeStart, int timeInterval)
{
	int gran = 50;
	int n = 7;
	int graphNum = 100;
	int layerNow = bTree->getLayer();
	string outputSuffix = "SUB";
	string inputSuffix = "sub"; 
    ofstream ofsQueryTime(outputDir + datasetName + "Query" + outputSuffix + ".txt");
    ofstream ofsAAE(outputDir + datasetName + "AAE" + outputSuffix + ".txt");
    ofstream ofsARE(outputDir + datasetName + "ARE" + outputSuffix + ".txt");
	for(int i = 0; i < n; i++)
	{
		int edgeNum = gran * (i + 1);
		string inputFileName = inputDir + to_string(edgeNum) + inputSuffix + ".txt";
		ifstream ifs;
		ifs.open(inputFileName);
		if (!ifs.is_open()) {
            std::cout << "ERROR OCCUR!" << std::endl;
            return;
	    }
		int testTimeStartPre, testTimeEndPre, testTimeStart, testTimeEnd;
		string src, dst;
		double areGraph = 0, aaeGraph = 0;
		long long sumTimeGraph = 0;
		while(!ifs.eof())
		{
			ifs >> testTimeStartPre >> testTimeEndPre;
			if(ifs.fail())
				break;
			int** idIndex =  new int*[layerNow + 1];
			for(int i = 0; i < layerNow + 1; i++)
				idIndex[i] = new int[10];
			for(int i = 0;i < layerNow + 1; i++)
			{
				for(int j = 0; j < 10; j++)
				{
					idIndex[i][j] = 0;
				}
			}
			testTimeStart = (testTimeStartPre - timeStart) / timeInterval;
			testTimeEnd = (testTimeEndPre - timeStart) / timeInterval;
			bTree->getQueryId(testTimeStart,testTimeEnd,idIndex);
			int weightEdgeReal = 0;
			int weightEstimate = 0;
			struct timeval queryGraphStart, queryGraphEnd;
			for(int j = 0; j < edgeNum; j++)
			{
				ifs >> src >> dst;
				weightEdgeReal += DataManager::getEdgeRealValue(src, dst, testTimeStart, testTimeEnd);
				gettimeofday(&queryGraphStart, NULL);
				for(int i = 0; i < idIndex[0][0]; i++)
				{
					weightEstimate += bTree->edgeQueryFirst(src, dst, idIndex[0][i+1], testTimeStart, testTimeEnd);
				}
				for(int i = 1; i <= layerNow; i++)
				{
					for(int j = 0; j < idIndex[i][0]; j++)
					{
						weightEstimate += bTree->edgeQueryOther(src, dst, idIndex[i][j+1], i);
					}
				}
				gettimeofday(&queryGraphEnd, NULL);
				sumTimeGraph += (queryGraphEnd.tv_sec - queryGraphStart.tv_sec) * 1000000LL + (queryGraphEnd.tv_usec - queryGraphStart.tv_usec);
			}
			areGraph += abs(weightEstimate - weightEdgeReal) * 1.0 / weightEdgeReal;
			aaeGraph += abs(weightEstimate - weightEdgeReal);
			for(int i = 0; i < layerNow; i++)
			{
				delete[] idIndex[i];
			}
			delete[] idIndex;
		}
		ofsAAE << aaeGraph / graphNum << endl;
		ofsARE << areGraph / graphNum << endl;
		ofsQueryTime << sumTimeGraph * 1.0 / graphNum << endl;
	}
}

void pathQuery(string inputDir, string outputDir,string datasetName, int timeStart, int timeInterval)
{
	int gran = 1;
	int n = 7;
	int pathNum = 1000;
	int layerNow = bTree->getLayer();
	string outputSuffix = "PATH";
	string inputSuffix = "path"; 
    ofstream ofsQueryTime(outputDir + datasetName + "Query" + outputSuffix + ".txt");
    ofstream ofsAAE(outputDir + datasetName + "AAE" + outputSuffix + ".txt");
    ofstream ofsARE(outputDir + datasetName + "ARE" + outputSuffix + ".txt");
	for(int i = 0; i < n; i++)
	{
		int hopNum = gran * (i + 1);
		string inputFileName = inputDir + to_string(hopNum) + inputSuffix + ".txt";
		ifstream ifs;
		ifs.open(inputFileName);
		if (!ifs.is_open()) {
            std::cout << "ERROR OCCUR!" << std::endl;
            return;
	    }
		int testTimeStartPre, testTimeEndPre, testTimeStart, testTimeEnd;
		string src, dst;
		double areGraph = 0, aaeGraph = 0;
		long long sumTimeGraph = 0;
		while(!ifs.eof())
		{
			ifs >> testTimeStartPre >> testTimeEndPre;
			if(ifs.fail())
				break;
			int** idIndex =  new int*[layerNow + 1];
			for(int i = 0; i < layerNow + 1; i++)
				idIndex[i] = new int[10];
			for(int i = 0; i < layerNow + 1; i++)
			{
				for(int j = 0; j < 10; j++)
				{
					idIndex[i][j] = 0;
				}
			}
			testTimeStart = (testTimeStartPre - timeStart) / timeInterval;
			testTimeEnd = (testTimeEndPre - timeStart) / timeInterval;
			bTree->getQueryId(testTimeStart, testTimeEnd, idIndex);
			int weightEdgeReal = 0;
			int weightEstimate = 0;
			struct timeval queryGraphStart, queryGraphEnd;
			for(int j = 0; j < hopNum; j++)
			{
				ifs >> src >> dst;
				weightEdgeReal += DataManager::getEdgeRealValue(src, dst, testTimeStart, testTimeEnd);
				gettimeofday(&queryGraphStart, NULL);
				for(int i = 0; i < idIndex[0][0]; i++)
				{
					weightEstimate += bTree->edgeQueryFirst(src, dst, idIndex[0][i+1], testTimeStart, testTimeEnd);
				}
				for(int i = 1; i <= layerNow; i++)
				{
					for(int j = 0; j < idIndex[i][0]; j++)
					{
						weightEstimate += bTree->edgeQueryOther(src, dst, idIndex[i][j+1], i);
					}
				}
				gettimeofday(&queryGraphEnd, NULL);
				sumTimeGraph += (queryGraphEnd.tv_sec - queryGraphStart.tv_sec) * 1000000LL + (queryGraphEnd.tv_usec - queryGraphStart.tv_usec);
			}
			areGraph += abs(weightEstimate - weightEdgeReal) * 1.0 / weightEdgeReal;
			aaeGraph += abs(weightEstimate - weightEdgeReal);
			for(int i = 0; i < layerNow; i++)
			{
				delete[] idIndex[i];
			}
			delete[] idIndex;
		}
		ofsAAE << aaeGraph / pathNum << endl;
		ofsARE << areGraph / pathNum << endl;
		ofsQueryTime << sumTimeGraph * 1.0 / pathNum <<endl;
	}
}

#endif