#ifndef BSKETCH_H
#define BSKETCH_H

#include "multiNode.h"
#include "Node.h"

class bsketch
{
public:
	const int pathNum  = 10;
	int fingerBasic; // fingerprint length of the overflow block
	int widthBasic;  // matrix size of the overflow block
	int widthFirst;  // matrix size of the leaf nodes
	int fSizeFirst;  // fingerprint length of the leaf nodes

    Node* rootFirst; 
	int heightFirst = 0;

	Node* insertNodeNowFirst;//aim to the first layer
	multiNode* insertNodeNowOther[100];
	multiNode* rootOther[100];

	int matrixNumOther[100]={0};
	int timeStampNum[100]={0};
	int widthOther[100]={0};
	int insertMatrixNumFirst;
	int layer;
	int pretime = -1;
    bsketch(int width,int fsize)
    {
        rootFirst = NULL;
		widthFirst = width;
		fSizeFirst = fsize;

		fingerBasic = fSizeFirst;
		widthBasic = widthFirst;

		insertNodeNowFirst = NULL;
		insertMatrixNumFirst  =0;
		memoryAllocated1 = 0;
		memoryAllocated2 = 0;
		memoryAllocated3 = 0;
		memoryAllocated4 = 0;
		memoryAllocated5 = 0;
		layer = 0;//the zero layer represent the precise layer,and then is 1,2,3..0.
		rfnum=2*ceil(log(r)/log(2));//the number of bit index need
		halfR=rfnum/2;
		rper=64/rfnum;//the number of index a uint64 can contain
		fvalue=new ul[fSizeFirst+1];
		fper=new int[fSizeFirst+1];
		for(int i=1;i<=fSizeFirst;i++){
			fvalue[i]=(((ul)0x1<<i)-1);
			fper[i]=64/i;
		}
		for(int i=0; i<100; i++)
		{
			insertNodeNowOther[i] = NULL;
			rootOther[i] = NULL;
		}
    }
    ~bsketch(){
    }

    Node** getPathNodeFirst(int timeInt,int& index)//return all the path index node
	{
		Node** pathNode = new Node*[pathNum];
		index =0;
		Node* temp = rootFirst;
		while(temp->timeIndex)
		{
			pathNode[index++] = temp;
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,timeInt);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}
		return pathNode;
	}

	Node* getValueNodeFirst(int timeInt)
	{
		Node* temp = rootFirst;
		while(temp->timeIndex)
		{
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,timeInt);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}
		return temp;
	}

	multiNode** getPathNodeOther(int timeInt,int& index,int whichLayer)//return all the path index node
	{
		multiNode** pathNode = new multiNode*[pathNum];
		index =0;
		multiNode* temp = rootOther[whichLayer];
		while(temp->timeIndex)
		{
			pathNode[index++] = temp;
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,timeInt);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}
		return pathNode;
	}

	multiNode* getValueNodeOther(int timeInt,int whichlayer)
	{
		multiNode* temp = rootOther[whichlayer];
		while(temp->timeIndex)
		{
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,timeInt);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}
		return temp;
	}

	int getMatrixFirstLayer()
	{
		return insertMatrixNumFirst;
	}

	void correctTime(int time)
	{
		pretime = time;
	}

	int getLayer()
	{
		return layer;
	}

	int getMatrixFirst()
	{
		return insertMatrixNumFirst;
	}

	void createLayer()
	{
		if(layer)
		{
			timeStampNum[layer + 1] = 0;
			multiNode* tempChild[3];
			for(int i = 0; i < 3; i++)
			{
				tempChild[i] = rootOther[layer-1]->child[i];
			}
			widthOther[layer] = 2 * widthOther[layer-1];
			multiNode* tempRoot = new multiNode();
			tempRoot->value = new multibasket(widthOther[layer],fSizeFirst-layer-1,layer+1);
			multibasket* valueNow = tempRoot->value;
			for(int i = 0; i < 3; i++)
			{
				multiNode* temp = tempChild[i];
				int cnt = 0;
				while(temp)
				{
					int total;
					int generalSize;
					int generalWidth;
					multibasket* tempValue = temp->value;
					if(cnt == 0)
					{
						generalWidth = widthOther[layer-1];
						generalSize = fSizeFirst - layer;
					}
					else
					{
						generalWidth = widthBasic;
						generalSize = fingerBasic;
					}
					total = generalWidth * generalWidth;
					for(int j = 0; j < total; j++)
					{
						for(int k = 0; k < s; k++)
						{
							int posR = j * s + k;
							int posId1, posId2, posOffset1, posOffset2;
							posId1 = posR / fper[generalSize];
							posOffset1 = posR % fper[generalSize];
							posId2 = posR / rper;
							posOffset2 = posR % rper;
							if(tempValue->weight[posR] == 0)
							{
								continue;
							}
							int srcId = ((tempValue->idx[posId2]) >> (rfnum * posOffset2)) & (fvalue[halfR]);
							int dstId = ((((tempValue->idx[posId2]) >> (posOffset2 * rfnum)) >> halfR) & (fvalue[halfR]));
							
							int srcValueGet = ((tempValue->src[posId1]) >> (posOffset1 * generalSize)) & (fvalue[generalSize]);
							int dstValueGet = (((tempValue->dst[posId1]) >> (posOffset1 * generalSize)) & (fvalue[generalSize]));
							int srcValue = recoverValue(srcValueGet, srcId, j / generalWidth, generalWidth, generalSize);
							int dstValue = recoverValue(dstValueGet, dstId, j % generalWidth, generalWidth, generalSize);
							int mainSrcHashValue = getHashValueInt(srcValue, fSizeFirst - layer - 1, widthOther[layer]);
							int mainDstHashValue = getHashValueInt(dstValue, fSizeFirst - layer - 1, widthOther[layer]);
							bool insertState = false;
							multiNode* tempNode = tempRoot;
							multiNode* preNode = NULL;
							int accessNum = 0;
							while(insertState == 0 && tempNode != NULL)
							{
								if(accessNum ==0)
									insertState = tempNode->recoverMatrix(mainSrcHashValue,mainDstHashValue,tempValue->weight[posR],widthOther[layer],fSizeFirst-layer-1);
								else
									insertState = tempNode->recoverMatrix(mainSrcHashValue,mainDstHashValue,tempValue->weight[posR],widthBasic,fingerBasic);
								preNode = tempNode;
								if(tempNode->child!=NULL)
								{
									tempNode = tempNode->child[0];
								}
								else
								{
									tempNode  =NULL;
								}
								accessNum++;
							}
							if(!insertState && overflowBlockFlag)
							{
								preNode->child =new multiNode*[1];
								multiNode* valueNode = new multiNode();
								valueNode->value = new multibasket(widthBasic,fingerBasic,layer+1);
								valueNode->recoverMatrix(mainSrcHashValue,mainDstHashValue,tempValue->weight[posR],widthBasic,fingerBasic);
								preNode->child[0] = valueNode;
							}
						}
					}
					if(temp->child)
					{
						temp = temp->child[0];
					}
					else
					{
						break;
					}
					cnt++;
				}
			}
			rootOther[layer] = tempRoot;
			insertNodeNowOther[layer] = tempRoot;
			matrixNumOther[layer] = 1;
			layer++;
		}
		else
		{
			timeStampNum[1] = 0;
			Node* tempChild[3];
			for(int i = 0; i < 3; i++)
			{
				tempChild[i] = rootFirst->child[i];
			}
			widthOther[0] = 2 * widthFirst;
			multiNode* tempRoot = new multiNode();
			tempRoot->value = new multibasket(widthOther[layer], fSizeFirst - layer - 1, layer + 1);
			multibasket* valueNow = tempRoot->value;
			matrixNumOther[layer] = 1;
			for(int i = 0; i < 3; i++)
			{
				Node* temp = tempChild[i];
				while(temp)
				{
					int total = widthFirst*widthFirst;
					basket* tempValue = temp->value;
					for(int j = 0; j < total; j++)
					{
						for(int k = 0; k < s; k++)
						{
							int posR = j * s + k;
							int posId1,posId2, posOffset1,posOffset2;
							posId1 = posR / fper[fSizeFirst];
							posOffset1 = posR % fper[fSizeFirst];
							posId2 = posR / rper;
							posOffset2 = posR % rper;
							if(tempValue->weight[posR] == 0)
							{
								continue;
							}
							int srcId = ((tempValue->idx[posId2])>>(rfnum*posOffset2))&(fvalue[halfR]);
							int dstId = ((((tempValue->idx[posId2]) >> (posOffset2*rfnum))>>halfR)&(fvalue[halfR]));
							int srcValueGet = ((tempValue->src[posId1])>>(posOffset1*fSizeFirst))&(fvalue[fSizeFirst]);
							int dstValueGet = (((tempValue->dst[posId1])>>(posOffset1*fSizeFirst))&(fvalue[fSizeFirst]));
							int srcValue = recoverValue(srcValueGet,srcId,j/widthFirst,widthFirst,fSizeFirst); //h值
							int dstValue = recoverValue(dstValueGet,dstId,j%widthFirst,widthFirst,fSizeFirst); 
							int mainSrcHashValue = getHashValueInt(srcValue,fSizeFirst-layer-1,widthOther[layer]);
							int mainDstHashValue = getHashValueInt(dstValue,fSizeFirst-layer-1,widthOther[layer]);
							bool insertState = false;
							multiNode* tempNode = tempRoot;
							multiNode* preNode = NULL;
							int accessNum = 0;
							while(insertState == 0&&(tempNode!=NULL))
							{
								if(accessNum ==0)
									insertState = tempNode->recoverMatrix(mainSrcHashValue,mainDstHashValue,tempValue->weight[posR],widthOther[layer],fSizeFirst-layer-1);
								else
									insertState = tempNode->recoverMatrix(mainSrcHashValue,mainDstHashValue,tempValue->weight[posR],widthBasic,fingerBasic);
								preNode = tempNode;
								if(tempNode->child!=NULL)
								{
									tempNode = tempNode->child[0];
								}
								else
								{
									tempNode  =NULL;
								}
								accessNum++;
							}
							if(!insertState && overflowBlockFlag)
							{
								preNode->child =new multiNode*[1];
								multiNode* valueNode = new multiNode();
								valueNode->value = new multibasket(widthBasic,fingerBasic,layer+1);
								valueNode->recoverMatrix(mainSrcHashValue,mainDstHashValue,tempValue->weight[posR],widthBasic,fingerBasic);
								preNode->child[0] = valueNode;
							}
						}
					}
					if(temp->child)
					{
						temp =temp->child[0];
					}
					else
					{
						break;
					}
				}
			}
			rootOther[layer] = tempRoot;
			insertNodeNowOther[0] = tempRoot;
			layer++;
		}
	}

    void insertFirstLayerWithoutOverflow(string src,string dst,int weightInt,int timeInt,int numsIndex)
    {
        if(insertNodeNowFirst==NULL)
        {
			rootFirst = new Node();
			rootFirst->value = new basket(widthFirst, fSizeFirst);
			timeStampNum[0] = 0;
			insertNodeNowFirst = rootFirst;
			insertMatrixNumFirst++;
            bool insert = rootFirst->insertMatrix(src,dst,weightInt,timeInt,widthFirst,fSizeFirst);
			if(!insert)
				cout<<"insert error!"<<endl;
			return;
        }
		bool insert = false;
		Node* tempInsertNode =insertNodeNowFirst;
		Node* preNode = NULL;
		while(!insert && (tempInsertNode!=NULL))
		{
			insert = tempInsertNode->insertMatrix(src,dst,weightInt,timeInt,widthFirst,fSizeFirst);
			preNode = tempInsertNode;
			if(tempInsertNode->child!=NULL)
			{
				tempInsertNode = tempInsertNode->child[0];
			}
			else
			tempInsertNode =NULL;
		}
		if(!insert)
		{	
			// timeStamp[timeStampIndex++] = pretime;
			timeStampNum[0]++;
			Node* valueNode = new Node();
			valueNode->value = new basket(widthFirst, fSizeFirst);
			valueNode->insertMatrix(src,dst,weightInt,timeInt,widthFirst,fSizeFirst);
			insertMatrixNumFirst++;
			insertNodeNowFirst = valueNode;
			int referIndex = 0;
			Node** path = getPathNodeFirst(pretime, referIndex);
			bool plug = false;
			for(int i = referIndex-1;i>=0;i--)
			{
				if((path[i]->size)<(degree-1))
				{
					plug = true;
					path[i]->timeIndex[path[i]->size] = pretime;
					(path[i]->size)+=1;
					Node* linkNode = path[i];
					for(int j = i;j<referIndex-1;j++)
					{
						Node* indexNewNode = new Node();
						indexNewNode->timeIndex = new int[degree-1];
						for(int i=0;i<degree-1;i++)
						{
							indexNewNode->timeIndex[i] = 0;
						}
						indexNewNode->child = new Node*[degree];
						for(int i=0;i<degree;i++)
						{
							indexNewNode->child[i] =NULL;
						}
						memoryAllocated5+=(sizeof(int)*(degree-1)+sizeof(Node*)*degree)/8;
						linkNode->child[linkNode->size]=indexNewNode;
						linkNode = indexNewNode;
					}
					linkNode->child[linkNode->size]=valueNode;
					break;
				}
			}
			delete[] path;
			if(!plug)
			{
				Node* indexNewNode = new Node();
				indexNewNode->timeIndex = new int[degree-1];
				for(int i=0;i<degree-1;i++)
				{
					indexNewNode->timeIndex[i] = 0;
				}
				indexNewNode->child = new Node*[degree];
				for(int i=0;i<degree;i++)
				{
					indexNewNode->child[i] =NULL;
				}
				memoryAllocated5+=(sizeof(int)*(degree-1)+sizeof(Node*)*degree)/8;
				indexNewNode->timeIndex[0] = pretime;
				indexNewNode->size = 1;
				indexNewNode->child[0]= rootFirst;
				rootFirst = indexNewNode;
				Node* tempNode = rootFirst;
				for(int i=0;i<referIndex;i++)
				{
					Node* indexNewNode2 = new Node();
					indexNewNode2->timeIndex = new int[degree-1];
					for(int i=0;i<degree-1;i++)
					{
						indexNewNode2->timeIndex[i] = 0;
					}
					indexNewNode2->child = new Node*[degree];
					for(int i=0;i<degree;i++)
					{
						indexNewNode2->child[i] =NULL;
					}
					memoryAllocated5+=(sizeof(int)*(degree-1)+sizeof(Node*)*degree)/8;
					tempNode->child[tempNode->size]=indexNewNode2;
					tempNode = indexNewNode2;
				}
				tempNode->child[tempNode->size]=valueNode;
			}
		}
    }

	void insertFirstLayer(string src,string dst,int weightInt,int timeInt,int numsIndex)
    {
        if(insertNodeNowFirst==NULL)
        {
			heightFirst++;
			rootFirst = new Node();
			rootFirst->value = new basket(widthFirst, fSizeFirst);
			timeStampNum[0] = 0;
			insertNodeNowFirst = rootFirst;
			insertMatrixNumFirst++;
            bool insert = rootFirst->insertMatrix(src, dst, weightInt, timeInt, widthFirst, fSizeFirst);
			if(!insert)
				cout<<"insert error!"<<endl;
			return;
        }
		bool insert = false;
		Node* tempInsertNode = insertNodeNowFirst;
		Node* preNode = NULL;

		while(!insert && (tempInsertNode != NULL))
		{
			insert = tempInsertNode->insertMatrix(src, dst, weightInt, timeInt, widthFirst, fSizeFirst);
			preNode = tempInsertNode;
			if(tempInsertNode->child != NULL)
			{
				tempInsertNode = tempInsertNode->child[0];
			}
			else
			tempInsertNode =NULL;
		}
		if(!insert)
		{
			if(pretime != timeInt) // a new matrix needs to be constructed
			{
				timeStampNum[0]++;
				Node* valueNode = new Node();
				valueNode->value = new basket(widthFirst, fSizeFirst);
				valueNode->insertMatrix(src,dst,weightInt,timeInt,widthFirst,fSizeFirst); // insert the item
				insertMatrixNumFirst++;
				insertNodeNowFirst = valueNode;
				int referIndex = 0;
				// get all nodes on the path from the root to the pretime
				Node** path = getPathNodeFirst(pretime, referIndex);
				bool plug = false;
				// propagates upward
				for(int i = referIndex - 1; i >= 0; i--)
				{
					if((path[i]->size) < (degree - 1))
					{
						plug = true;
						path[i]->timeIndex[path[i]->size] = pretime;
						(path[i]->size) += 1;
						Node* linkNode = path[i];
						// Building filler nodes
						for(int j = i; j < referIndex - 1; j++)
						{
							Node* indexNewNode = new Node();
							indexNewNode->timeIndex = new int[degree-1];
							for(int i = 0; i < degree - 1; i++)
							{
								indexNewNode->timeIndex[i] = 0;
							}
							indexNewNode->child = new Node*[degree];
							for(int i=0; i<degree; i++)
							{
								indexNewNode->child[i] =NULL;
							}
							memoryAllocated5 += (sizeof(int) * (degree - 1) + sizeof(Node*) * degree) / 8;
							linkNode->child[linkNode->size] = indexNewNode;
							linkNode = indexNewNode;
						}
						linkNode->child[linkNode->size] = valueNode;
						break;
					}
				}
				delete[] path;
				// None of the nodes on the path can accommodate this timestamp
				if(!plug)
				{
					// constructing non-leaf nodes
					heightFirst++;
					Node* indexNewNode = new Node();
					indexNewNode->timeIndex = new int[degree-1];
					for(int i = 0; i < degree - 1; i++)
					{
						indexNewNode->timeIndex[i] = 0;
					}
					indexNewNode->child = new Node*[degree];
					for(int i = 0; i < degree; i++)
					{
						indexNewNode->child[i] = NULL;
					}
					memoryAllocated5 += (sizeof(int) * (degree - 1) + sizeof(Node*) * degree) / 8;
					indexNewNode->timeIndex[0] = pretime;
					indexNewNode->size = 1;
					indexNewNode->child[0]= rootFirst;
					rootFirst = indexNewNode;
					Node* tempNode = rootFirst;
					for(int i = 0; i < referIndex; i++)
					{
						Node* indexNewNode2 = new Node();
						indexNewNode2->timeIndex = new int[degree-1];
						for(int i = 0; i < degree - 1; i++)
						{
							indexNewNode2->timeIndex[i] = 0;
						}
						indexNewNode2->child = new Node*[degree];
						for(int i = 0;i < degree; i++)
						{
							indexNewNode2->child[i] = NULL;
						}
						memoryAllocated5 += (sizeof(int) * (degree - 1) + sizeof(Node*) * degree) / 8;
						tempNode->child[tempNode->size] = indexNewNode2;
						tempNode = indexNewNode2;
					}
					tempNode->child[tempNode->size] = valueNode;
				}
			}
			else
			{
				preNode->child =new Node*[1];
				Node* valueNode = new Node();
				valueNode->value = new basket(widthFirst, fSizeFirst);
				valueNode->insertMatrix(src, dst, weightInt, timeInt, widthFirst, fSizeFirst);
				preNode->child[0] = valueNode;
			} 
		}
    }


	void insertOtherLayerPara(string src,string dst,int weightInt,int timeInt,int whichLayer)
    {
		int layerNum = (int)pow(4,whichLayer);
		int curIndexNum = timeStampNum[whichLayer];
		int mapFirst = layerNum*(curIndexNum+1);
		int compareTime = getTimeStamp(mapFirst);
		if(compareTime != 0 && timeInt > compareTime)
		{
			timeStampNum[whichLayer]++;
			matrixNumOther[whichLayer-1]++;
			multiNode* valueNode = new multiNode();
			valueNode->value = new multibasket(widthOther[whichLayer-1],fSizeFirst-whichLayer,whichLayer);
			valueNode->insertMatrix(src,dst,weightInt,widthOther[whichLayer-1],fSizeFirst-whichLayer);
			insertNodeNowOther[whichLayer-1] = valueNode;
			int referIndex = 0;
			multiNode** path = getPathNodeOther(compareTime, referIndex,whichLayer-1);
			bool plug = false;
			for(int i = referIndex-1;i>=0;i--)
			{
				if((path[i]->size)<(degree-1))
				{
					plug = true;
					path[i]->timeIndex[path[i]->size] = compareTime;
					(path[i]->size)+=1;
					multiNode* linkNode = path[i];
					for(int j = i;j<referIndex-1;j++)
					{
						multiNode* indexNewNode = new multiNode();
						indexNewNode->timeIndex = new int[degree-1];
						for(int i=0;i<degree-1;i++)
						{
							indexNewNode->timeIndex[i] = 0;
						}
						indexNewNode->child = new multiNode*[degree];
						for(int i=0;i<degree;i++)
						{
							indexNewNode->child[i] =NULL;
						}
						memoryAllocated5+=(sizeof(int)*(degree-1)+sizeof(multiNode*)*degree)/8;
						linkNode->child[linkNode->size]=indexNewNode;
						linkNode = indexNewNode;
					}
					linkNode->child[linkNode->size]=valueNode;
					break;
				}
			}
			delete[] path;
			if(!plug)
			{
				multiNode* indexNewNode = new multiNode();
				indexNewNode->timeIndex = new int[degree-1];
				for(int i=0;i<degree-1;i++)
				{
					indexNewNode->timeIndex[i] = 0;
				}
				indexNewNode->child = new multiNode*[degree];
				for(int i=0;i<degree;i++)
				{
					indexNewNode->child[i] =NULL;
				}
				memoryAllocated5+=(sizeof(int)*(degree-1)+sizeof(multiNode*)*degree)/8;
				indexNewNode->timeIndex[0] = compareTime;
				indexNewNode->size = 1;
				indexNewNode->child[0]= rootOther[whichLayer-1];
				rootOther[whichLayer-1] = indexNewNode;
				multiNode* tempNode = rootOther[whichLayer-1];
				for(int i=0;i<referIndex;i++)
				{
					multiNode* indexNewNode2 = new multiNode();
					indexNewNode2->timeIndex = new int[degree-1];
					for(int i=0;i<degree-1;i++)
					{
						indexNewNode2->timeIndex[i] = 0;
					}
					indexNewNode2->child = new multiNode*[degree];
					for(int i=0;i<degree;i++)
					{
						indexNewNode2->child[i] =NULL;
					}
					memoryAllocated5+=(sizeof(int)*(degree-1)+sizeof(multiNode*)*degree)/8;
					tempNode->child[tempNode->size]=indexNewNode2;
					tempNode = indexNewNode2;
				}
				tempNode->child[tempNode->size]=valueNode;

			}
		}
		else
		{
			bool insert = false;
			multiNode* preNode = NULL;
			multiNode* tempNode = insertNodeNowOther[whichLayer-1];
			multibasket* valueNow = tempNode->value;
			int accessNum = 0;
			while(insert == 0 && tempNode != NULL)
			{
				if(accessNum==0)
				{
					insert = tempNode->insertMatrix(src, dst, weightInt, widthOther[whichLayer-1], fSizeFirst-whichLayer);
				}
				else
				{
					insert = tempNode->insertMatrix(src, dst, weightInt, widthBasic, fingerBasic);
				}
				preNode = tempNode;
				if(tempNode->child!=NULL)
				{
					tempNode = tempNode->child[0];
				}
				else
				{
					tempNode  =NULL;
				}
				accessNum++;
			}
			if(!insert && overflowBlockFlag)
			{
				preNode->child = new multiNode*[1];
				multiNode* valueNode = new multiNode();
				valueNode->value = new multibasket(widthBasic,fingerBasic,whichLayer);
				valueNode->insertMatrix(src, dst, weightInt, widthBasic, fingerBasic);
				preNode->child[0] = valueNode;
			}
		}
    }

	int edgeQueryFirst(string src, string dst,int index,int timeS,int timeE)
	{
		int layerSize = 1;
		int time = getTimeStamp((index+1)*layerSize);
		
		Node* temp = rootFirst;
		while(temp->timeIndex)
		{
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,time);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}

		int weightGetSum = 0;
		while(temp)
		{
			pair<int, int>tp =  temp->edgeQueryNodeFirst(src,dst,widthFirst,fSizeFirst,timeS,timeE);
			weightGetSum += tp.first;
			if(tp.second == 1)
				break;
			if(temp->child)
			{
				temp = temp->child[0];
			}
			else
			{
				break;
			}
				
		}
		return weightGetSum;
	}

	int nodeQueryFirst(string s, int index,int timeS,int timeE,int type)
	{
		int layerSize = 1;
		int time = getTimeStamp((index+1)*layerSize);
		
		Node* temp = rootFirst;
		while(temp->timeIndex)
		{
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,time);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}

		int weightGetSum = 0;
		while(temp)
		{
			weightGetSum += temp->nodeQueryNodeFirst(s,widthFirst,fSizeFirst,timeS,timeE,type);
			if(temp->child)
			{
				temp = temp->child[0];
			}
			else
			{
				break;
			}
				
		}
		return weightGetSum;
	}

	int edgeQueryOther(string src, string dst,int index,int whichlayer)
	{
		int layerSize = (int)pow(4,whichlayer);
		int time = getTimeStamp((index+1)*layerSize);
		multiNode* temp = rootOther[whichlayer-1];
		while(temp->timeIndex)
		{
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,time);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}
		int weightGet = 0;
		int access = 0;
		while(temp)
		{
			if(access == 0)
				weightGet += temp->edgeQueryNodeOther(src, dst, widthOther[whichlayer-1], fSizeFirst - whichlayer);
			else
				weightGet += temp->edgeQueryNodeOther(src, dst, widthBasic, fingerBasic);
			if(temp->child)
			{
				temp = temp->child[0];
			}
			else
			{
				break;
			}
			access++;
		}
		return weightGet;
	}

	int nodeQueryOther(string s,int index,int whichlayer,int type)
	{
		int layerSize = (int)pow(4,whichlayer);
		int time = getTimeStamp((index+1)*layerSize);
		multiNode* temp = rootOther[whichlayer-1];
		while(temp->timeIndex)
		{
			int* upIndex = lower_bound(temp->timeIndex,temp->timeIndex+temp->size,time);
			int upIndexInt = upIndex-(temp->timeIndex);
			temp = temp->child[upIndexInt];
		}
		int weightGet = 0;
		int access = 0;
		while(temp)
		{
			if(access == 0)
			{
				weightGet += temp->nodeQueryNodeOther(s, widthOther[whichlayer-1], fSizeFirst-whichlayer, type);
			}
			else
			{
				weightGet += temp->nodeQueryNodeOther(s, widthBasic, fingerBasic, type);
			}
			if(temp->child)
			{
				temp = temp->child[0];
			}
			else
			{
				break;
			}
			access++;
		}
		return weightGet;
	}


	void getQueryId(int timeStart,int timeEnd,int** storeId)
	{
		int startLeft, endLeft, startLeftValue, endLeftValue, startRight, endRight, startRightValue, endRightValue;
		getStartandEnd(startLeft, startLeftValue, startRight, startRightValue, timeStart);
		getStartandEnd(endLeft, endLeftValue, endRight, endRightValue, timeEnd);
		int startIndex = startRight;
		int endIndex = endRight;
		if(timeEnd > lastTime){
			timeEnd = lastTime;
		}
		int completeMatrix = endIndex - startIndex -1;
		int completeMatrixIndexLeft,completeMatrixIndexRight;
		int timeLeftStart,timeLeftEnd,timeRightStart,timeRightEnd;
		int updateNum = 0;
		if(timeEnd == endRightValue)
		{
			completeMatrix++;
			completeMatrixIndexRight = endIndex-1;
		}	
		else
		{
			completeMatrixIndexRight = endIndex - 2;
			storeId[0][0]++;
			int num = storeId[0][0];
			storeId[0][num] = endIndex-1;
		}
		if((startLeftValue + 1) == timeStart)
		{
			completeMatrix++;
			completeMatrixIndexLeft = startIndex - 1;
		}
		else
		{
			completeMatrixIndexLeft = startIndex;
			if(storeId[0][0]==1&&storeId[0][1]==startIndex-1)
			{
				;
			}
			else
			{
				storeId[0][0]++;
				int num = storeId[0][0];
				storeId[0][num] = startIndex-1;
			}
			
		}
		
		if(completeMatrixIndexRight>=completeMatrixIndexLeft)
		{
			double doubleCompleteMatrix = (double)completeMatrix;
			double result = log(doubleCompleteMatrix)/log(4);
			int maxLayer = floor(result);
			int nextLayer;
			int flag = 0;
			for(int i=maxLayer;i>=0;i--)
			{
				int layerSize = (int)pow(4,i);
				int tempIndex = completeMatrixIndexLeft;
				int indexBelongTo = completeMatrixIndexLeft/layerSize;
				int modValue = completeMatrixIndexLeft%layerSize;
				if(modValue!=0)
				{
					tempIndex+=(layerSize-modValue);
				}
				while(tempIndex+layerSize-1<=completeMatrixIndexRight)
				{
					storeId[i][0]++;
					int num = storeId[i][0];
					storeId[i][num] = tempIndex/layerSize;
					flag = 1;
					nextLayer = i -1;
					if(updateNum==0)
					{
						timeLeftStart  = completeMatrixIndexLeft;
						timeLeftEnd = tempIndex-1;
						timeRightStart = tempIndex+layerSize;
						timeRightEnd = completeMatrixIndexRight;
						tempIndex = tempIndex + layerSize;
						updateNum++;
					}
					else
					{
						timeRightStart = tempIndex+layerSize;
						timeRightEnd = completeMatrixIndexRight;
						tempIndex = tempIndex + layerSize;
						updateNum++;
					}
					
				}
				if(flag)
					break;
			}
			if(timeLeftStart<=timeLeftEnd)
			{
				for(int i= nextLayer;i>=0;i--)
				{
					int layerSize = (int)pow(4,i);
					while((timeLeftEnd - layerSize +1)>=timeLeftStart)
					{
						storeId[i][0]++;
						int num = storeId[i][0];
						storeId[i][num] = timeLeftEnd/layerSize;
						timeLeftEnd -=layerSize;
					}
				}
			}
			if(timeRightStart<=timeRightEnd)
			{
				for(int i= nextLayer;i>=0;i--)
				{
					int layerSize = (int)pow(4,i);
					while((timeRightStart + layerSize -1)<=timeRightEnd)
					{
						storeId[i][0]++;
						int num = storeId[i][0];
						storeId[i][num] = timeRightStart/layerSize;
						timeRightStart +=layerSize;
					}
				}
			}
		}
		
		
	}

	double getMemoryAll()//MB
	{
		double sumMemory;
		for(int i =0;i<=layer;i++)
		{
			sumMemory += memoryEvery[i];
		}
		return sumMemory*8*1.0/1024/1024;
	}


	void getUtilizeRate(multiNode* root,int level)
	{
		if(root==NULL)
		{
			return;
		}
		if(root->value!=NULL)
		{
			cout<<"edgeNum= "<<root->size<<endl;
			cout<<"level= "<<level<<endl;
		}
		if(root->child!=NULL)
		{
			for(int i=0;i<805;i++)
			{
				if(root->child[i]!=NULL)
				{
					getUtilizeRate(root->child[i],level+1);
				}
				else
				{
					break;
				}
			}
		}
	}

	// test
	// Get the value of the ith valid timestamp
	int getTimeStamp(int indexOther){
		if(indexOther > timeStampNum[0]) return lastTime;
		Node* temp1 = rootFirst;
		Node* temp = temp1;
		int height = 1;
		while(temp1->timeIndex){
			height++;
			temp1 = temp1->child[0];
		}
		// int heightNow = heightFirst;

		int sumTimestamp = 0;
		int factor = 1;
		int cnt[100] = {0};
		for(int i = 0; i < height - 1; i++){
			if(i == 0) sumTimestamp += 1;
			else{
				sumTimestamp += factor * (degree - 1);
				factor *= degree;
			}
			cnt[i] = sumTimestamp;
		}
		for(int i = 0; i < height - 1; i++){
			int numIndex = indexOther / cnt[height - 2 - i];
			if(numIndex > degree - 1) return 0;
			indexOther = indexOther % cnt[height - 2 - i];
			if(indexOther == 0) return temp->timeIndex[numIndex - 1];
			temp = temp->child[numIndex];
			if(temp == NULL) return 0;
		}
		return 0;
	}

	void getStartandEnd(int& start, int& startValue, int& end, int& endValue, int point){
		Node* temp = rootFirst;
		int sumTimestamp = 0;
		int factor = 1;
		int cnt[100] = {0};
		for(int i = 0; i < heightFirst - 1; i++){
			if(i == 0) sumTimestamp += 1;
			else{
				sumTimestamp += factor * (degree - 1);
				factor *= degree;
			}
			cnt[i] = sumTimestamp;
		}
		start = 0;
		startValue = -1;
		end = INT_MAX;
		endValue = lastTime;
		int sumCnt = 0;
		for(int i = 0; i < heightFirst - 1; i++){
			int index = lower_bound(temp->timeIndex, temp->timeIndex + temp->size, point) - temp->timeIndex;
			if(index != 0) startValue = max(startValue, temp->timeIndex[index - 1]);
			if(index < temp->size){
				if(temp->timeIndex[index] == point){
					end = sumCnt + (index + 1) * cnt[heightFirst - 2 - i];   
					start = end - 1;
					endValue = point;
					temp = temp->child[index];
					while(temp->timeIndex){
						startValue = temp->timeIndex[degree - 2];
						temp = temp->child[degree - 1];
					}
					return;
				}
				endValue = min(endValue, temp->timeIndex[index]);
			} 
			sumCnt += cnt[heightFirst - 2 - i] * index;
			temp = temp->child[index];

		}
		start = sumCnt;
		end = start + 1;
	}

};

#endif