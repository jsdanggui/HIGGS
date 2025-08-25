#include "utils.h"

using namespace std;

int main(int argc, char* argv[])
{
	string trainFilePrefix = "../dataset/trainSet/";
	string testFilePrefix = "../dataset/testSet/";
	string datasetName = "Lkml";
	string testFilePath = testFilePrefix + datasetName + "/";
	string trainFilePath =  trainFilePrefix + datasetName + ".txt";
	int leafFingerLength = 19, leafWidth = 16;
	bool paraInsert = true;
	bool edgeQueryFlag = true;
	bool nodeQueryFlag = false;
	bool subgraphQueryFlag = false;
	bool pathQueryFlag = false;
	bool groundType = false;
	int timeInterval = 1;
	string outputDir = "../build/result/";
	for(int i = 0; i < argc; i++)
	{
		if(strcmp(argv[i], "-dataset") == 0)
		{
			datasetName = argv[++i];
			trainFilePath = trainFilePrefix + argv[i] + ".txt";
			testFilePath = testFilePrefix + argv[i] + "/"; 
		}
		if(strcmp(argv[i], "-fingerprint") == 0)
		{
			leafFingerLength = atoi(argv[++i]);
		}
		if(strcmp(argv[i], "-width") == 0)
		{
			leafWidth = atoi(argv[++i]);
		}
		if(strcmp(argv[i], "-para") == 0)
		{
			paraInsert = true;
		}
		if(strcmp(argv[i], "-seq") == 0)
		{
			paraInsert = false;
		}
		if(strcmp(argv[i], "-outputDir") == 0)	
		{
			outputDir = argv[++i];
		}
		if(strcmp(argv[i], "-edgeQuery") == 0)	
		{
			edgeQueryFlag = true;
		}
		if(strcmp(argv[i], "-nodeQuery") == 0)	
		{
			nodeQueryFlag = true;
			groundType = true;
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
	timeStart = getDatasetStartTime(trainFilePath);
	DataManager::updateGroudTruth(trainFilePath, groundType, timeStart, timeInterval);
	if(paraInsert)
	{
		insertParallel(leafWidth, leafFingerLength, trainFilePath, outputDir, datasetName, timeStart, timeInterval);
	} 
	else
	{
		insertSequential(leafWidth, leafFingerLength, trainFilePath, outputDir, datasetName, timeStart, timeInterval);
	}
	if(edgeQueryFlag)
	{
		edgeQuery(testFilePath, outputDir, datasetName, timeStart, timeInterval);
	}
	if(nodeQueryFlag)
	{
		nodeQuery(testFilePath, outputDir, datasetName, timeStart, timeInterval, 0);
		nodeQuery(testFilePath, outputDir, datasetName, timeStart, timeInterval, 1);
	}
	if(subgraphQueryFlag)
	{
		subgraphQuery(testFilePath, outputDir, datasetName, timeStart, timeInterval);
	}
	if(pathQueryFlag)
	{
		pathQuery(testFilePath, outputDir, datasetName, timeStart, timeInterval);
	}
    return 0;
}