#ifndef _CMSKETCH_H
#define _CMSKETCH_H

#include "BOBHASH32.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <cmath>
using namespace std;


class CMSketch
{
public:
    uint32_t w = 0;
    uint32_t *counters;
    int d = 0;
    BOBHash32 * bobhash[6];//max is six

    CMSketch(uint32_t w1,int dp)
    {
        w = w1;
        counters = new uint32_t[w];
        for(int i=0;i<w;i++)
        {
            counters[i] = 0;
        }
        d = dp;
        for(int i=0;i<d;i++)
        bobhash[i] = new BOBHash32(i+1000);
    }

    ~CMSketch()
    {
        delete []counters; 
        for(int i=0;i<d;i++)
        {
            delete bobhash[i];
        }
    }

    void insert(string s)
    {
        for(int i=0;i<d;i++)
        {
            int p =bobhash[i]->run(s.c_str(),s.size()) % w;
            counters[p]++;
        }
    } 

    int query(string s)
    {
        int ans = INT32_MAX;
        for(int i=0;i<d;i++)
        {
            int p =bobhash[i]->run(s.c_str(),s.size()) % w;
            if(counters[p]<ans)
            ans = counters[p];
        }
        return ans;
    }
};


#endif