#ifndef _TCM_H
#define _TCM_H
#include "HashFunction.h"
#include "bucket.h"
#include <math.h>
#include <iostream>
#include <memory.h>
#include <string>
#include <vector>
using namespace std;
class tcm
{
private:
    ui layer;
    ui bucketWidth;
    ui bucketSize;
    ui bucketWay;
    ui width;
    ui depth;
    ui num;
    bucket** value;
public:
    tcm(ui width, ui depth, ui num, ui layer, ui bucketWidth, ui bucketWay);
    ~tcm();
    // void insert(string v1, string v2, ui weight);
    void insert(string v1, string v2, int weight, ui time);
    ui edgeQuery(string v1, string v2, ui start, ui end);
    ui nodeQuery(string v, ui start, ui end, int type);
    void getPerfectCover(ui ts, ui te, vector<pair<ui,ui>>& intervalSet);
};


tcm::tcm(ui width, ui depth, ui num, ui layer, ui bucketWidth, ui bucketWay)
{
    this->width = width;
    this->depth = depth;
    this->num = num;
    this->bucketWidth = bucketWidth;
    this->layer = layer;
    this->bucketSize = layer * bucketWidth;
    this->bucketWay = bucketWay;
    value = new bucket*[num];
    for(ui i = 0; i < num; i++)
    {
        ui size = width * depth;
        value[i] = new bucket[size];
        for(ui j = 0; j < size; j++)
        {
            value[i][j].initialBucket(this->bucketSize);
        }
    }
}

tcm::~tcm()
{
    for(ui i = 0; i < num; i++)
    {
        delete[] value[i];
    }
    delete[] value;
}

void tcm::insert(string v1, string v2, int weight, ui time)
{
    for(ui i = 0; i < num; i++)
    {
        ui hash1 = ((*hfunc[i])((unsigned char*)(v1.c_str()), v1.length()));
		ui hash2 = ((*hfunc[i])((unsigned char*)(v2.c_str()), v2.length()));

        hash1 = hash1 % depth;
        hash2 = hash2 % width;
        value[i][hash1 * width + hash2].insert(weight, time, bucketWay, layer, bucketWidth);
    }
}

void tcm::getPerfectCover(ui ts, ui te, vector<pair<ui,ui>>& intervalSet)
{
    ui t1 = ts;
    while(t1 <= te)
    {
        ui t2;
        if(t1 % 2 == 1)
        {
            t2 = t1;
        }
        else
        {
            ui g = 2;
            while(t1 % (2*g) == 0)
            {
                g = 2 * g;
            }
            ui g1 = (ui)pow(2, floor(log(te - t1 + 1)/log(2)));
            t2 = t1 + min(g, g1) - 1;
        }
        intervalSet.push_back(make_pair(t1, t2));
        t1 = t2 + 1;
    }
}

ui tcm::edgeQuery(string v1, string v2, ui start, ui end)
{
    vector<pair<ui,ui>>intervalSet;
    getPerfectCover(start, end, intervalSet);
    ui W = 0;
    for(ui i = 0; i < intervalSet.size(); i++)
    {
        ui l = log(intervalSet[i].second - intervalSet[i].first + 1)/log(bucketWay);
        string v = to_string((ui)ceil(intervalSet[i].first/(ui)pow(bucketWay, l)));
        ui o = ((*hfunc[l%10])((unsigned char*)(v.c_str()), v.length()));
        o = o % bucketWidth;
        ui w = 1000000000;//max value
        for(ui j = 0; j < num; j++)
        {
            ui hash1 = ((*hfunc[j])((unsigned char*)(v1.c_str()), v1.length()));
            ui hash2 = ((*hfunc[j])((unsigned char*)(v2.c_str()), v2.length()));

            hash1 = hash1 % depth;
            hash2 = hash2 % width;
            ui bucketWeight = value[j][hash1 * width + hash2].timeQuery(l * bucketWidth + o);
            w = min(w, bucketWeight);
        }
        W += w;
    }
    return W;
}

ui tcm::nodeQuery(string v1, ui start, ui end, int type)//type = 0 represent source node
{
    vector<pair<ui,ui>>intervalSet;
    getPerfectCover(start, end, intervalSet);
    ui W = 0;
    for(ui i = 0; i < intervalSet.size(); i++)
    {
        ui l = log(intervalSet[i].second - intervalSet[i].first + 1)/log(bucketWay);
        string v = to_string((ui)ceil(intervalSet[i].first/(ui)pow(bucketWay, l)));
        ui o = ((*hfunc[l%10])((unsigned char*)(v.c_str()), v.length()));
        o = o % bucketWidth;
        ui w = 1000000000;//max value
        for(ui j = 0; j < num; j++)
        {
            if(type == 0)
            {
                ui hash1 = ((*hfunc[j])((unsigned char*)(v1.c_str()), v1.length()));
                hash1 = hash1 % depth;
                ui tempSum = 0;
                for(ui k = 0; k < width; k++)
                {
                    tempSum += value[j][hash1 * width + k].timeQuery(l * bucketWidth + o);
                }
                w = min(w, tempSum);
            }
            else
            {
                ui hash1 = ((*hfunc[j])((unsigned char*)(v1.c_str()), v1.length()));
                hash1 = hash1 % width;
                ui tempSum = 0;
                for(ui k = 0; k < depth; k++)
                {
                    tempSum += value[j][k * width + hash1].timeQuery(l * bucketWidth + o);
                }
                w = min(w, tempSum);
            }
        }
        W += w;
    }
    return W;
}
#endif