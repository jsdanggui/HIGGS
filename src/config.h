#ifndef _CONFIG_H
#define _CONFIG_H

#include <iostream>
#include <fstream>
#include <algorithm>
#include <sys/time.h>
#include <cmath>
#include <vector>
#include <stdlib.h>
#include <map>
#include <unordered_map>
#include <thread>
#include <string>
#include <climits>
#include "hashTable.h"
using namespace std;

typedef unsigned long long uint64;
typedef unsigned int ui;
typedef uint32_t weightSize;
typedef unsigned long long ul;

#define prime 739
#define bigger_p 1048576
#define timer 5

const int timeInterval  = 1;
const int r = 4;
const int p = 16;
const int s = 3;
const int degree = 801;
const double threFactor = 0.8;

int lastTime;
int memoryEvery[100]={0};
int matrixEvery[100]={0};
uint64 memoryAllocated1,memoryAllocated2,memoryAllocated3,memoryAllocated4,memoryAllocated5;
int timeStart;
int overflowBlockFlag = 1;
int *fper;
ul* fvalue;
int rfnum;
int halfR;
int rper;

struct countNode
{
    int val = -1;
    int cnt = 0;
};

int recoverValue(int tmp_g,int tmp_s,int k,int w,int f)
{
    int shifter = tmp_g;
    for (int v = 0; v < tmp_s; v++)
        shifter = (shifter*timer + prime) % bigger_p;

    int tmp_h = k;
    int x = ceil((shifter-k)*1.0/w);
    tmp_h = tmp_h+w*x-shifter;

    int val = (tmp_h << f) + tmp_g;
    return val;
}

unsigned int getHashValue(string s1,int fsize,int width)
{
    unsigned int hash1 = (*hfunc[0])((unsigned char*)(s1.c_str()), s1.length());

    unsigned int tmp = pow(2,fsize)-1;
    unsigned int g1 = hash1 & tmp;
    if(g1==0) g1+=1;
    unsigned int h1 = (hash1>>fsize)%width;
    unsigned int k1 = (h1<<fsize)+g1;
    return k1;
}

unsigned int getHashValueInt(int hash,int fsize,int width)
{
    unsigned int tmp = pow(2,fsize)-1;
    unsigned int g1 = hash & tmp;
    if(g1==0) g1+=1;
    unsigned int h1 = (hash>>fsize)%width;
    unsigned int k1 = (h1<<fsize)+g1;
    return k1;
}
#endif