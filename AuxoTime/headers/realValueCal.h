#ifndef _REALVALUECAL_H
#define _REALVALUECAL_H

#include<iostream>
#include<string>
#include<vector>
#include<queue>
#include<set>
#include<map>
#include<cmath>
#include<stdlib.h>
#include<bitset>
#include<memory.h>
#include <sys/time.h>
#include "omp.h"
#include<time.h>
#include <fstream>
#include <string.h>
#include <math.h>
#include <algorithm>
#include <sstream>
using namespace std;


struct testNode
{
    int time;
    int weight;
    testNode(int t,int w):time(t),weight(w){}
};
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

int getNodeRealValue(uint32_t s,int timeStart,int timeEnd,int type)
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

#endif