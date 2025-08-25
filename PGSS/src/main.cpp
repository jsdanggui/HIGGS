#include <iostream>
#include <string>
#include "../headers/utils.h"
// #include "tcm.h"
using namespace std;

int main(int argc, char* argv[])
{
    ui sketchNum = 7;
    const ui way = 2;
    string fileName;
    ui width, depth;
    ui startTime;
    ui layer;
    ui bucketWidth;
    //choose one
    ui nodeQueryFlag = 0;
    ui edgeQueryFlag = 1;
    ui timeRangeKinds = 7;
    ui rangetype[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int dataset = 1;
    string datasetName;
    int subgraphQueryFlag = 0;
    int pathQueryFlag = 0;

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
		if(strcmp(argv[i], "-edgeQuery") == 0)	
		{
			edgeQueryFlag = true;
		}
		if(strcmp(argv[i], "-nodeQuery") == 0)	
		{
			nodeQueryFlag = true;
		}
		if(strcmp(argv[i], "-subgraphQuery") == 0)	
		{
			subgraphQueryFlag = true;
		}
		if(strcmp(argv[i], "-pathQuery") == 0)	
		{
			pathQueryFlag = true;
		}
        if(strcmp(argv[i], "-layer") == 0){
            layer = atoi(argv[++i]);
        }
        if(strcmp(argv[i], "-sketch_num") == 0){
            sketchNum = atoi(argv[++i]);
        }
        if(strcmp(argv[i], "-bucket_width") == 0){
            bucketWidth = sketchNum = atoi(argv[++i]);
        }
    }

    switch (dataset)
    {
    case 1:
        fileName = "../../dataset/trainSet/Lkml.txt";
        width = 164;
        depth = 164;
        datasetName = "lkml";
        layer = 29;
        bucketWidth = 10;
        break;
    case 2: 
        fileName = "../../dataset/trainSet/Wiki.txt";
        width = 688;
        depth = 688;
        datasetName = "wiki";
        layer = 30;
        bucketWidth = 15;
        break;
    case 3:
        fileName = "../../dataset/trainSet/Stack.txt";
        width = 1344;
        depth = 1344;
        datasetName = "stack";
        layer = 29;
        bucketWidth = 10;
        break;
    default:
    break;
    }
    startTime = getDatasetStartTime(fileName);
    updateGroudTruth(fileName, 0, startTime);
    updateGroudTruth(fileName, 1, startTime);
    pgssInsert(startTime, width, depth, sketchNum, way, layer, bucketWidth, fileName, datasetName);
    if(subgraphQueryFlag)
    {
        subgraphQuery(datasetName, startTime);
    }
    if(pathQueryFlag)
    {
        pathQuery(datasetName, startTime);
    }
    if(nodeQueryFlag)
    {
        pgssNodeQuery(timeRangeKinds, rangetype, datasetName, startTime);
    }
    if(edgeQueryFlag)
    {
        pgssEdgeQuery(timeRangeKinds, rangetype, datasetName, startTime);
    }
    return 0;
}