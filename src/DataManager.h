#ifndef _DATAMANAGER_H
#define _DATAMANAGER_H

#include <map>
#include <vector>
#include <fstream>
#include <algorithm>

struct testNode
{
    int time;
    int weight;
    testNode(int t, int w):time(t), weight(w){}
};

class DataManager
{
private:
    static std::map<std::pair<std::string, std::string>, std::vector<testNode>> tn;
    static std::map<std::string, std::vector<testNode>> srcNode;
    static std::map<std::string, std::vector<testNode>> dstNode;
public:
    static void updateGroudTruth(std::string fileName, int type, int timeStart, int timeInterval);
    static int getEdgeRealValue(std::string s, std::string d, int timeStart, int timeEnd);
    static int getNodeRealValue(std::string s, int timeStart, int timeEnd, int type);
};

std::map<std::pair<std::string, std::string>, std::vector<testNode>> DataManager::tn;
std::map<std::string, std::vector<testNode>> DataManager::srcNode;
std::map<std::string, std::vector<testNode>> DataManager::dstNode;

void DataManager::updateGroudTruth(std::string fileName, int type, int timeStart, int timeInterval)
{
	std::ifstream ifs;
	ifs.open(fileName);
	std::string src, dst;
    int weight, time;
	int timePeriod;
	if(!type)
	{
		while(!ifs.eof())
		{
			ifs >> src >> dst >> weight >> time;
			if(ifs.fail())
			{
				break;
			}
			timePeriod = (time - timeStart) / timeInterval;
			std::pair<std::string, std::string>pr = make_pair(src, dst);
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
			ifs >> src >> dst >> weight >> time;
			if(ifs.fail())
				break;
			
			timePeriod = (time - timeStart) / timeInterval;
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

int DataManager::getEdgeRealValue(std::string s, std::string d, int timeStart, int timeEnd)
{
	std::pair<std::string, std::string>pr = make_pair(s, d);
	int weightStart, weightEnd, weightReal;
	auto it = lower_bound(tn[pr].begin(), tn[pr].end(), timeStart, [](const testNode& a, int target){return a.time < target;});
	auto its = lower_bound(tn[pr].begin(), tn[pr].end(), timeEnd, [](const testNode& a, int target){return a.time < target;});
	if(its == tn[pr].end())
	{
		if(tn[pr].size() == 0)
			return 0;
		weightEnd = tn[pr][tn[pr].size() - 1].weight;
	}
	else if((*its).time == timeEnd)
	{
		weightEnd = (*its).weight;
	}
	else
	{
		if(its == tn[pr].begin())
		{
			weightEnd = 0;
		}
		else
		{
			weightEnd = (*(its - 1)).weight;
		}

	}
	if(it == tn[pr].begin())
	{
		weightStart = 0;
	}
	else
	{
		weightStart = (*(it - 1)).weight;
	}
	weightReal = weightEnd - weightStart;
	return weightReal;
}

int DataManager::getNodeRealValue(std::string s, int timeStart, int timeEnd, int type)
{
	if(!type)
	{
		int weightStartSrc, weightEndSrc, weightRealSrc;
		auto itSrc = lower_bound(srcNode[s].begin(), srcNode[s].end(), timeStart, [](const testNode& a, int target){return a.time < target;});
		auto itsSrc = lower_bound(srcNode[s].begin(), srcNode[s].end(), timeEnd, [](const testNode& a, int target){return a.time < target;});
		if(itsSrc == srcNode[s].end())
		{
			weightEndSrc = srcNode[s][srcNode[s].size() - 1].weight;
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
				weightEndSrc = (*(itsSrc - 1)).weight;
			}

		}
		if(itSrc == srcNode[s].begin())
		{
			weightStartSrc = 0;
		}
		else
		{
			weightStartSrc = (*(itSrc - 1)).weight;
		}
		weightRealSrc = weightEndSrc - weightStartSrc;
		return weightRealSrc;
	}
	else
	{
		int weightStartDst, weightEndDst, weightRealDst;
		auto itDst = lower_bound(dstNode[s].begin(), dstNode[s].end(), timeStart, [](const testNode& a, int target){return a.time < target;});
		auto itsDst = lower_bound(dstNode[s].begin(), dstNode[s].end(), timeEnd, [](const testNode& a, int target){return a.time < target;});
		if(itsDst == dstNode[s].end())
		{
			weightEndDst = dstNode[s][dstNode[s].size() - 1].weight;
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
				weightEndDst = (*(itsDst - 1)).weight;
			}

		}
		if(itDst == dstNode[s].begin())
		{
			weightStartDst = 0;
		}
		else
		{
			weightStartDst = (*(itDst - 1)).weight;
		}
		weightRealDst = weightEndDst - weightStartDst;
		return weightRealDst;
	}
}


#endif