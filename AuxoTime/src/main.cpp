#include "AuxoTime.h"
using namespace std;

int main(int argc, char* argv[])
{
	int dataset = 1;
	string filename,nodeSrcName,nodeDstName,edgeName,datasetName;
	switch (dataset)
	{
	case 1:
		filename = "../../dataset/trainSet/Lkml.txt";
		nodeSrcName = "../../dataset/testSet/Lkml/";
		nodeDstName = "../../dataset/testSet/Lkml/";
		edgeName = "../../dataset/testSet/Lkml/";
		datasetName = "lkml";
		break;
	
	case 2:
		filename = "../../dataset/trainSet/Wiki.txt";
		nodeSrcName = "../../dataset/testSet/Wiki/";
		nodeDstName = "../../dataset/testSet/Wiki/";
		edgeName = "../../dataset/testSet/Wiki/";
		datasetName = "wiki";
		break;
	
	case 3:
		filename = "../../dataset/trainSet/Stack.txt";
		nodeSrcName = "../../dataset/testSet/Stack/";
		nodeDstName = "../../dataset/testSet/Stack/";
		edgeName = "../../dataset/testSet/Stack/";
		datasetName = "stack";
		break;
	default:
		break;
	}


string prefix = "";
#if defined(MEM)
	prefix = "MEM";
#endif

    time_type startTime;  
    uint32_t width = 100;
    uint32_t granularityLength = 1 , gl = 1, fingerprintLen = 16;
    int cols = 4;
    int candidate = 16;
	int edgeTestFlag = 1;
	int nodeTestFlag = 0;
	int subgraphQueryFlag = 0;
	int pathQueryFlag = 0;
    int paraInsert = 1;
	bool kick = false, cache_align = false;
	startTime = getDatasetStartTime(filename);
	string fileDir = "../build/result/";


	for (int i = 0; i < argc; i++) {
		if (strcmp(argv[i], "-dataset") == 0) {
			dataset = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-fplength") == 0) {
			fingerprintLen = atoi(argv[++i]);
		}
		if (strcmp(argv[i], "-para_ins") == 0) {
			paraInsert = true;
		}
		if (strcmp(argv[i], "-seq_ins") == 0) {
			paraInsert = false;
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


	updateGroudTruth(filename,0,startTime,granularityLength);
	updateGroudTruth(filename,1,startTime,granularityLength);
	
	if(paraInsert){
		timeval paraInsertStart, paraInsertEnd;
 		gettimeofday( &paraInsertStart, NULL);
		auxoTimeParallelInsert(startTime,granularityLength,gl,width,candidate,fingerprintLen,cols,cols,kick,cache_align,filename);
		gettimeofday( &paraInsertEnd, NULL);
		long long paraInsertAllTime =  (paraInsertEnd.tv_sec - paraInsertStart.tv_sec) * 1000000LL + (paraInsertEnd.tv_usec - paraInsertStart.tv_usec);//us
		cout<<"paraInsertAllTime= "<<paraInsertAllTime<<"us"<<endl;
		cout<<"memory = "<<auxoTimePara->getMemoryUse()*1.0/1024/1024<<endl;
    }  
    else{
		timeval seqInsertStart, seqInsertEnd;
		gettimeofday( &seqInsertStart, NULL);
		auxoTimeSequentialInsert(startTime,granularityLength,gl,width,candidate,fingerprintLen,cols,cols,kick,cache_align,filename);
		gettimeofday( &seqInsertEnd, NULL);
		long long seqInsertAllTime = (seqInsertEnd.tv_sec - seqInsertStart.tv_sec) * 1000000LL + (seqInsertEnd.tv_usec - seqInsertStart.tv_usec);//us
		cout<<"seqInsertAllTime= "<<seqInsertAllTime<<"us"<<endl;
		cout<<"memory = "<<auxoTimeSeq->getMemoryUse()*1.0/1024/1024<<endl;
    }
	if(edgeTestFlag){
		edgeQueryTest(edgeName, datasetName, startTime, prefix, fileDir);
	}
	if(nodeTestFlag){
		nodeQueryTest(nodeSrcName, nodeDstName, datasetName, startTime, prefix, fileDir);
	}
	if(subgraphQueryFlag){
		auxoTimePara->subgraphQuery(datasetName, startTime, granularityLength, prefix);
	}
	if(pathQueryFlag){
		auxoTimePara->pathQuery(datasetName, startTime, granularityLength, prefix);
	}
    return 0;
}