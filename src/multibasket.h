#ifndef _MULTIBASKET_H
#define _MULTIBASKET_H

#include "config.h"

class multibasket
{
public:
	uint64* src;
	uint64* dst;
	weightSize* weight;
	uint64* idx;
	~multibasket()
	{
		delete []src;
		delete []dst;
		delete []weight;
		delete []idx;
	}
	multibasket(int width,int fsize,int whichLayer)
	{
		//for test
		matrixEvery[whichLayer]++;


		int matrixSizeOther = width*width*s;

		weight = new weightSize[matrixSizeOther];
		memset(weight, 0, sizeof(weightSize) * matrixSizeOther);
		memoryAllocated1 += matrixSizeOther * sizeof(weightSize) / 8;

		int num;
		num=matrixSizeOther/fper[fsize]+1;

		src = new uint64[num];
		memset(src, 0, sizeof(uint64) * num);
		memoryAllocated2 += ((matrixSizeOther*fsize)/64);

		num=matrixSizeOther/fper[fsize]+1;

		dst = new uint64[num];
		memset(dst, 0, sizeof(uint64) * num);
		memoryAllocated2 += ((matrixSizeOther*fsize)/64);

		num = matrixSizeOther / rper + 1;

		idx = new uint64[num];
		memset(idx, 0, sizeof(uint64)*num);
		memoryAllocated3+=num;

		memoryEvery[whichLayer]+=((matrixSizeOther*sizeof(weightSize)/8)+((matrixSizeOther*fsize)/64)+((matrixSizeOther*fsize)/64)+num);
	}
};

#endif