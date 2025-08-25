#ifndef _BASKET_H
#define _BASKET_H

#include "config.h"

class basket
{
public:
	uint64* src;
	uint64* dst;
	weightSize* weight;
	ui*  time;
	uint64* idx;

	~basket()
	{
		delete []src;
		delete []dst;
		delete []weight;
		delete []time;
		delete []idx;
	}

	basket(int widthFirst, int fsize)
	{
		matrixEvery[0]++;

		int matrixSizeFirst = widthFirst*widthFirst*s;

		weight = new weightSize[matrixSizeFirst];
		memset(weight,0,sizeof(weightSize)*matrixSizeFirst);
		memoryAllocated1+=matrixSizeFirst*sizeof(weightSize)/8;

		int num;
		num=matrixSizeFirst/fper[fsize]+1;

		src = new uint64[num];
		memset(src, 0, sizeof(uint64) * num);
		memoryAllocated2+=((matrixSizeFirst*fsize)/64);

		num=matrixSizeFirst/fper[fsize]+1;

		dst = new uint64[num];
		memset(dst, 0, sizeof(uint64)*num);
		memoryAllocated2+=((matrixSizeFirst*fsize)/64);

		num=matrixSizeFirst/rper+1;

		idx = new uint64[num];
		memset(idx, 0, sizeof(uint64)*num);
		memoryAllocated3+=num;

		time = new ui[matrixSizeFirst];
		memset(time, 0, sizeof(ui) * matrixSizeFirst);
		memoryAllocated4+=matrixSizeFirst*sizeof(ui)/8;

		memoryEvery[0]+=(matrixSizeFirst*sizeof(weightSize)/8+((matrixSizeFirst*fsize)/64)+((matrixSizeFirst*fsize)/64)+num+matrixSizeFirst*sizeof(ui)/8);
		
	}
};

#endif