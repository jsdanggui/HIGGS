#ifndef _MULTINODE_H
#define _MULTINODE_H

#include "multibasket.h"

class multiNode
{
public:
	int* timeIndex;
    multibasket* value;
    multiNode** child;
    int size;
	
public:
	multiNode()
	{
		timeIndex =NULL;
		child =NULL;
		value =NULL;
		size = 0;
	}

	// ~multiNode()
	// {
	// 	for(int i = 0; i < size; i++)
	// 	{
	// 		delete child[i];
	// 	}
	// 	delete[] child;
	// 	delete value;
	// 	delete[] timeIndex;
	// }



	bool insertMatrix(string s1, string s2,int weight, int width,int fsize)
    {	
		unsigned int hash1 = (*hfunc[0])((unsigned char*)(s1.c_str()), s1.length());
		unsigned int hash2 = (*hfunc[0])((unsigned char*)(s2.c_str()), s2.length());
		unsigned int tmp = pow(2,fsize)-1;
		unsigned int g1 = hash1 & tmp;
		if(g1==0) g1+=1;
		unsigned int h1 = (hash1>>fsize)%width;
		unsigned int g2 = hash2 & tmp;
		if(g2==0) g2+=1;
		unsigned int h2 = (hash2>>fsize)%width;
		
		unsigned int k1 = (h1<<fsize)+g1;
		unsigned int k2 = (h2<<fsize)+g2;
	
		int* tmp1 = new int[r];
		int* tmp2 = new int[r];
		tmp1[0] = g1;
		tmp2[0] = g2;
		for(int i=1;i<r;i++)
		{
			tmp1[i]=(tmp1[i-1]*timer+prime)%bigger_p;
			tmp2[i]=(tmp2[i-1]*timer+prime)%bigger_p;
		}
		bool inserted = false;
		long key = g1+g2; 
		for(int i=0;i<p;i++)
		{
			key = (key*timer+prime)%bigger_p;
			int index = key%(r*r);
			int index1 = index/r;
			int index2 = index%r;
			int p1 = (h1+tmp1[index1])%width;
			int p2 = (h2+tmp2[index2])%width;
			int pos = p1*width + p2;
			for (int j = 0; j < s; j++)
			{
				int posR = pos*s+j;
				int posId1,posId2, posOffset1,posOffset2;
				posId1 = posR / fper[fsize];
				posOffset1 = posR % fper[fsize];
				posId2 = posR / rper;
				posOffset2 = posR % rper;
				int srcValue = ((value->src[posId1])>>(posOffset1*fsize))&(fvalue[fsize]);
				if ( ((((value->idx[posId2])>>(posOffset2*rfnum))&(fvalue[rfnum])) == (index1|(index2<<halfR)) ) && (srcValue== g1) && ((((value->dst[posId1])>>(posOffset1*fsize))&(fvalue[fsize]))== g2))
				{
					value->weight[posR] += weight;
					inserted = true;
					break;
				}
				if (srcValue== 0)
				{
					value->idx[posId2] |=((uint64)(index1|(index2<<halfR))<<(posOffset2*rfnum));
					value->src[posId1] |= ((uint64)g1<<(posOffset1*fsize));
					value->dst[posId1] |= ((uint64)g2<<(posOffset1*fsize));
					value->weight[posR] = weight;
					inserted = true;
					break;
				}
			}
			if(inserted)
			{
				size++;
				break;
			}
		}
		delete [] tmp1;
		delete [] tmp2;
	    return inserted;
    }

	bool recoverMatrix(int hash1, int hash2,int weight, int width,int fsize)
    {	
		unsigned int tmp = pow(2,fsize)-1;
		unsigned int g1 = hash1 & tmp;
		if(g1==0) g1+=1;
		unsigned int h1 = (hash1>>fsize)%width;
		unsigned int g2 = hash2 & tmp;
		if(g2==0) g2+=1;
		unsigned int h2 = (hash2>>fsize)%width;
		
		unsigned int k1 = (h1<<fsize)+g1;
		unsigned int k2 = (h2<<fsize)+g2;
	
		int* tmp1 = new int[r];
		int* tmp2 = new int[r];
		tmp1[0] = g1;
		tmp2[0] = g2;
		for(int i=1;i<r;i++)
		{
			tmp1[i]=(tmp1[i-1]*timer+prime)%bigger_p;
			tmp2[i]=(tmp2[i-1]*timer+prime)%bigger_p;
		}
		bool inserted = false;
		long key = g1+g2; 
		for(int i=0;i<p;i++)
		{
			key = (key*timer+prime)%bigger_p;
			int index = key%(r*r);
			int index1 = index/r;
			int index2 = index%r;
			int p1 = (h1+tmp1[index1])%width;
			int p2 = (h2+tmp2[index2])%width;
			int pos = p1*width + p2;
			for (int j = 0; j < s; j++)
			{
				int posR = pos*s+j;
				int posId1,posId2, posOffset1,posOffset2;
				posId1 = posR / fper[fsize];
				posOffset1 = posR % fper[fsize];
				posId2 = posR / rper;
				posOffset2 = posR % rper;
				int srcValue = ((value->src[posId1])>>(posOffset1*fsize))&(fvalue[fsize]);
				if ( ((((value->idx[posId2])>>(posOffset2*rfnum))&(fvalue[rfnum])) == (index1|(index2<<halfR)) ) && (srcValue== g1) && ((((value->dst[posId1])>>(posOffset1*fsize))&(fvalue[fsize]))== g2))
				{
					value->weight[posR] += weight;
					inserted = true;
					break;
				}
				if (srcValue== 0)
				{
					value->idx[posId2] |=((uint64)(index1|(index2<<halfR))<<(posOffset2*rfnum));
					value->src[posId1] |= ((uint64)g1<<(posOffset1*fsize));
					value->dst[posId1] |= ((uint64)g2<<(posOffset1*fsize));
					value->weight[posR] = weight;
					inserted = true;
					break;
				}
			}
			if(inserted)
			{
				size++;
				break;
			}
		}
		delete [] tmp1;
		delete [] tmp2;
	    return inserted;
    }



	int edgeQueryNodeOther(string s1,string s2,int width,int fsize)
	{
		int sum = 0;
		unsigned int hash1 = (*hfunc[0])((unsigned char*)(s1.c_str()), s1.length());
		unsigned int hash2 = (*hfunc[0])((unsigned char*)(s2.c_str()), s2.length());
		int tmp = pow(2, fsize) - 1;
		unsigned int g1 = hash1 & tmp;
		if (g1 == 0) g1 += 1;
		unsigned int h1 = (hash1 >> fsize) % width;
		unsigned int g2 = hash2 & tmp;
		if (g2 == 0) g2 += 1;
		unsigned int h2 = (hash2 >> fsize) % width;
		int* tmp1 = new int[r];
		int* tmp2 = new int[r];
		tmp1[0] = g1;
		tmp2[0] = g2;
		for (int i = 1; i<r; i++)
		{
			tmp1[i] = (tmp1[i - 1] * timer + prime) % bigger_p;
			tmp2[i] = (tmp2[i - 1] * timer + prime) % bigger_p;
		}
		long key = g1 + g2;

		for (int i = 0; i<p; i++)
		{
			key = (key * timer + prime) % bigger_p;
			int index = key % (r*r);
			int index1 = index / r;//candidate bucket 
			int index2 = index%r;
			int p1 = (h1 + tmp1[index1]) % width;//row
			int p2 = (h2 + tmp2[index2]) % width;//column
			int pos = p1*width + p2;
			for (int j = 0; j<s; j++)
			{
				int posR = pos*s+j;
				int posId1,posId2, posOffset1,posOffset2;
				posId1 = posR / fper[fsize];
				posOffset1 = posR % fper[fsize];
				posId2 = posR / rper;
				posOffset2 = posR % rper;
				int srcValue = ((value->src[posId1])>>(posOffset1*fsize))&(fvalue[fsize]);
				if (((((value->idx[posId2])>>(posOffset2*rfnum))&(fvalue[rfnum])) == (index1|(index2<<halfR)) ) && (srcValue== g1) && ((((value->dst[posId1])>>(posOffset1*fsize))&(fvalue[fsize]))== g2))
				{
					sum += value->weight[posR];
				}
			}
		}

		delete []tmp1;
		delete []tmp2;
		return sum;
	}

	int nodeQueryNodeOther(string s1,int width,int fsize,int type)
	{
		int sumWeight = 0;
		unsigned int hash1 = (*hfunc[0])((unsigned char*)(s1.c_str()), s1.length());
		int tmp=pow(2,fsize)-1;
		unsigned int g1=hash1 & tmp;
		if(g1==0) g1+=1;
		unsigned int h1 = (hash1>>fsize)%width;
		int* tmp1 = new int[r];
		tmp1[0] = g1;
		for (int i = 1; i < r; i++)
		{
			tmp1[i] = (tmp1[i - 1] * timer + prime) % bigger_p;
		}

		int posId1,posId2, posOffset1,posOffset2;
		int posP,posR;
		if(type == 0)
		{
			for (int i = 0; i < r; i++)
			{ 
				int p1 = (h1 + tmp1[i]) % width;
				for (int k = 0; k < width; k++)
				{
					int pos = p1*width + k;
					for (int j = 0; j < s; ++j)
					{
						posR = pos*s+j;
						posId1 = posR / fper[fsize];
						posOffset1 = posR % fper[fsize];
						ui srcValue = ((value->src[posId1])>>(posOffset1*fsize))&(fvalue[fsize]);
						if(srcValue != g1)continue;

						posId2 = posR / rper;
						posOffset2 = posR % rper;
						int idGet = ((value->idx[posId2]) >> (posOffset2*rfnum))&(fvalue[halfR]);
						if (idGet == i)
						{
							sumWeight+=value->weight[posR];
						}
					}
				}	
			}
		}
		else
		{
			int p1[10];
			for(int i = 0; i < r; i++)
			{
				p1[i] = (h1 + tmp1[i]) % width;
			}
			int widthStart = 0;
			for (int k = 0; k < width; k++)
			{
				for(int i = 0; i < r; i++)
				{
					int pos = widthStart + p1[i];
					for(int j = 0; j < s; j++)
					{
						posR = pos*s+j;
						posId1 = posR / fper[fsize];
						posOffset1 = posR % fper[fsize];
						int fGet = ((value->dst[posId1])>>(posOffset1*fsize))&(fvalue[fsize]);
						if(fGet != g1)continue;

						posId2 = posR / rper;
						posOffset2 = posR % rper;
						int idGet = (((value->idx[posId2]) >> (posOffset2*rfnum))>>halfR)&(fvalue[halfR]);
						if (idGet == i)
						{
							sumWeight+=value->weight[posR];
						}
					}
				}
				widthStart += width;
			}
		}
		delete[] tmp1;
		return sumWeight;
	}

};

#endif