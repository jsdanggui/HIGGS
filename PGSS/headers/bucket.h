#ifndef _BUCKET_H
#define _BUCKET_H
#include <math.h>
#include <string>
#include <iostream>
#include <memory.h>
#include "HashFunction.h"

typedef unsigned int ui;


class bucket
{
private:
    int* value;
public:
    static long long memoryCost;//byte
    // bucket(ui layer, ui width);
    bucket();
    static double getMemory(){
        return memoryCost * 1.0/1024/1024;
    }
    void initialBucket(ui size);
    void insert(int weight, ui time, ui bucketWay, ui layer, ui bucketWidth);
    ui timeQuery(ui offset);
    ~bucket();
};
long long bucket::memoryCost = 0;

bucket::bucket()
{
    value = NULL;
}

void bucket::initialBucket(ui size)
{
    value = new int[size];
    memoryCost += sizeof(ui) * size;
    memset(value, 0, sizeof(ui) * size);
}


void bucket::insert(int weight, ui time, ui bucketWay, ui layer, ui bucektWidth)//time is solved before
{
    ui l = (ui)ceil(log(time)/log(bucketWay));
    for(ui i = 0; i <= l; i++)
    {
        ui g = (ui)pow(bucketWay, i);
        string v = to_string(time/g);
        ui o = ((*hfunc[i%10])((unsigned char*)(v.c_str()), v.length()));
        o = o % bucektWidth;
        value[i * bucektWidth + o] += weight;
    }
}

ui bucket::timeQuery(ui offset)
{
    return value[offset];
}

bucket::~bucket()
{
    delete[] value;
}

#endif