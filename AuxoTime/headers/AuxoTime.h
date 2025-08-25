#ifndef AUXOTIME_H
#define AUXOTIME_H

#include "querysupportstruct.h"
#include "realValueCal.h"
#include <thread>
using namespace std;
int countNum = 0;


// #define MEM


time_type getDatasetStartTime(string datasetPath) {
	ifstream ifs;
	ifs.open(datasetPath);
	if(!ifs.is_open()) {
		cout << "Open dataset error! Path = " << datasetPath << endl;
		return -1;
	}
	int64_t s, d;
	weight_type w;
	time_type startTime;
	ifs >> s >> d >> w >> startTime;
	ifs.close();
	if(startTime > 0) 
		return startTime - 1;
	else
		return -1;
}

class AuxoTime
{
public:
    struct window {
		int level;
		int number;
	};
    bool cache_align = false;
	bool kick = false;
	const uint32_t row_addrs;			// the row addrs
	const uint32_t column_addrs;		// the column_addrs

	uint32_t timeslice_len;
	uint32_t width;
	time_type start_time;
    vector<AuxoPro*>auxoLayers;
    uint32_t p_num;
	uint32_t fingerLen;


private:
    void decompose(int L, int point, int type, vector<window>& win, int curlayer);
	void secondPowerDecompose(int start, int end, vector<window>& win, int level);
public:
    AuxoTime(time_type startTime, uint32_t timesliceLength, uint32_t gl, uint32_t width,uint32_t candidate, uint32_t fingerprintLength, bool cache_align, bool kick, uint32_t row_addrs = 4, uint32_t column_addrs = 4);
    ~AuxoTime();
    void insert(uint32_t s, uint32_t d, weight_type w, time_type t);
	void levelInsert(int level, uint32_t s, uint32_t d, weight_type w, time_type t);
    uint32_t edgeQuery(uint32_t s, uint32_t d, time_type start, time_type end);
	uint32_t nodeQuery(uint32_t v, int type, time_type start, time_type end);
    bool reachabilityQuery(uint32_t s, uint32_t d, time_type start, time_type end);
    AuxoPro* getLayer(int i);
	time_type getStartTime();	
	void setTimesliceLength(uint32_t timesliceLength);
	uint32_t getTimesliceLength();
	void addLayer(AuxoPro *layer);
	uint64 getMemoryUse();
	uint64 memoryAnalysis();
	uint32_t getSize();
	void subgraphQuery(string datasetName, int startTime, int granularityLength, string prefix);
	void pathQuery(string datasetName, int startTime, int granularityLength, string prefix);
};

/******************* static variables *************************/
static AuxoTime* auxoTimeSeq;
static AuxoTime* auxoTimePara;
/******************* static variables *************************/

/******************** update functions ************************/
int auxoTimeSequentialInsert(time_type startTime,uint32_t granularityLength,uint32_t gl,uint32_t width,uint32_t pNum,uint32_t fingerprintLen,
uint32_t row_addrs,uint32_t col_addrs,bool kick,bool cache_align, string filename) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << filename << endl;
		return -1;
	}
	auxoTimeSeq = new AuxoTime(startTime,granularityLength, gl,width, pNum, fingerprintLen, cache_align, kick, row_addrs, col_addrs);	
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1, level = 0, datanum = 0;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		auxoTimeSeq->insert(s, d, w, t);
		datanum++;
	}
	ifs.close();
	return 0;
}

int insertAuxoTimeParaNot(AuxoTime* pg, int64_t fpLength, int level, string filename, int line) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "error in open file " << endl;
		return -1;
	}
	ifs.seekg(fpLength);
	int64_t s, d;
	weight_type w;
	time_type t;
	int datanum = line;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		pg->levelInsert(level, s, d, w, t);
		datanum++;
	}
	return 0;
}

int insertAuxoTimePara(AuxoTime* pg, int64_t fpLength, int level, string filename, int line) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "error in open file " << endl;
		return -1;
	}
	ifs.seekg(fpLength);
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1;
	int tempLevel =level;
	vector<thread*>childs;
	int datanum = line;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		int tt = ceil((double)(t - pg->getStartTime()) / (double)pg->getTimesliceLength());
#ifdef MEM
		if ((flag == 1) && (tt > 2 * pg->getLayer(level)->getGranularity())) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
			while(tt > 2 * pg->getLayer(level)->getGranularity())
			{
				AuxoPro* gs = new AuxoPro(pg->width,pg->row_addrs,pg->p_num,pg->fingerLen,2 * pg->getLayer(level)->getGranularity());
				pg->addLayer(gs);
				level++;
				pg->levelInsert(level, s, d, w, t);
			}
			for(int i=tempLevel+1;i<=level-1;i++)
			{
				thread* child = new thread(insertAuxoTimeParaNot, pg, length, i, filename, line);
				childs.push_back(child);
			}
			thread* child = new thread(insertAuxoTimePara, pg, length, level, filename, line);
			childs.push_back(child);
			
#else
		if ((flag == 1) && (tt > pg->getLayer(level)->getGranularity())) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
			while(tt>pg->getLayer(level)->getGranularity())
			{
				AuxoPro* gs = new AuxoPro(pg->getLayer(level));
				pg->addLayer(gs);
				level++;
				pg->levelInsert(level, s, d, w, t);
			}
			for(int i=tempLevel+1;i<=level-1;i++)
			{
				thread* child = new thread(insertAuxoTimeParaNot, pg, length, i, filename, line);
				childs.push_back(child);
			}
			thread* child = new thread(insertAuxoTimePara, pg, length, level, filename, line);
			childs.push_back(child);
			
#endif	
		}
		pg->levelInsert(tempLevel, s, d, w, t);
		datanum++;
	}
	ifs.close();
	for(int i=0;i<childs.size();i++)
	{
		childs[i]->join();
	}
	for(int i=0;i<childs.size();i++)
	{
		delete childs[i];
	}
	return 0;
}


int auxoTimeParallelInsert(time_type startTime,uint32_t granularityLength,uint32_t gl,uint32_t width,uint32_t pNum,uint32_t fingerprintLen,
uint32_t row_addrs,uint32_t col_addrs,bool kick,bool cache_align, string filename) {
	ifstream ifs;
	ifs.open(filename);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << filename << endl;
		return -1;
	}
	auxoTimePara = new AuxoTime(startTime, granularityLength, gl, width, pNum, fingerprintLen, cache_align, kick, row_addrs, col_addrs);
	int64_t s, d;
	weight_type w;
	time_type t;
	int flag = 1, level = 0, datanum = 0;
	vector<thread*>childs;

	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		int tt = ceil((double)(t - startTime) / (double)granularityLength);

#ifdef MEM
		if ((flag == 1) && (tt > 2 * (auxoTimePara->getLayer(level)->getGranularity()))) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
			while(tt > 2 * (auxoTimePara->getLayer(level)->getGranularity()))
			{
				//AuxoPro* gs = new AuxoPro(auxoTimePara->getLayer(level));
				AuxoPro* gs = new AuxoPro(width,row_addrs,pNum,fingerprintLen,2 * (auxoTimePara->getLayer(level)->getGranularity()));
				auxoTimePara->addLayer(gs);
				level++;
				auxoTimePara->levelInsert(level, s, d, w, t);
			}
			for(int i=1;i<=level-1;i++)
			{
				thread* child = new thread(insertAuxoTimeParaNot, auxoTimePara, length, i, filename, line);
				childs.push_back(child);
			}
			thread* child = new thread(insertAuxoTimePara, auxoTimePara, length, level, filename, line);
			childs.push_back(child);
		
#else
		if ((flag == 1) && (tt > (auxoTimePara->getLayer(level)->getGranularity()))) {
			flag = 0;
			int line = datanum + 1;
			int64_t length = ifs.tellg();
			while(tt > (auxoTimePara->getLayer(level)->getGranularity()))
			{
				AuxoPro* gs = new AuxoPro(auxoTimePara->getLayer(level));
				auxoTimePara->addLayer(gs);
				level++;
				auxoTimePara->levelInsert(level, s, d, w, t);
			}
			for(int i=1;i<=level-1;i++)
			{
				thread* child = new thread(insertAuxoTimeParaNot, auxoTimePara, length, i, filename, line);
				childs.push_back(child);
			}
			thread* child = new thread(insertAuxoTimePara, auxoTimePara, length, level, filename, line);
			childs.push_back(child);
			
#endif	
		}
		auxoTimePara->levelInsert(0, s, d, w, t);
		datanum++;  
	}
	ifs.close();
	for(int i=0;i<childs.size();i++)
	{
		childs[i]->join();
	}
	for(int i=0;i<childs.size();i++)
	{
		delete childs[i];
	}
	return 0;
}
/******************update functions ***************************/
AuxoPro* AuxoTime::getLayer(int i) {
	if(i >= this->auxoLayers.size()) {
		cout << "The index " << i << " of the multi-layers is out of range!" << endl;
		exit(-1);
	}
	if(this->auxoLayers[i] == NULL) {
		cout << "Error in getLayer()!" << endl;
		exit(-1);
	}
	return this->auxoLayers[i];
}

void AuxoTime::addLayer(AuxoPro *layer) {
	this->auxoLayers.push_back(layer);
}


AuxoTime::AuxoTime(time_type startTime, uint32_t timesliceLength, uint32_t gl, uint32_t width,uint32_t candidate, uint32_t fingerprintLength, bool cache_align, bool kick, uint32_t row_addrs, uint32_t column_addrs):
row_addrs(row_addrs), column_addrs(column_addrs), start_time(startTime), timeslice_len(timesliceLength), width(width),p_num(candidate), cache_align(cache_align), kick(kick),fingerLen(fingerprintLength)
{
    AuxoPro* layer = new AuxoPro(width,row_addrs,p_num,fingerprintLength,gl);

	if(layer == NULL) {
		cout << "ERROR NULL Pointer!" << endl;
		getchar();
		exit(-1);
	}
	auxoLayers.reserve(100);
	auxoLayers.push_back(layer);
}

AuxoTime::~AuxoTime()
{
    for (vector<AuxoPro*>::iterator it = auxoLayers.begin(); it != auxoLayers.end(); it++) {
		delete* it;
	}
	vector<AuxoPro*>().swap(auxoLayers);
}

void AuxoTime::insert(uint32_t s, uint32_t d, weight_type w, time_type t) {
    double auxoMatrixTime = 0;
#ifdef MEM
	uint32_t tt = ceil((double)(t - start_time) / (double)timeslice_len);
	while(tt > 2* auxoLayers[auxoLayers.size() - 1]->getGranularity())
	{
        AuxoPro* layer = new AuxoPro(width,row_addrs,p_num,fingerLen,2* auxoLayers[auxoLayers.size() - 1]->getGranularity());
		this->auxoLayers.push_back(layer);
	}

	for (uint32_t i = 0; i < auxoLayers.size(); i++) {
		uint32_t winNum = ceil((double)tt / (double)auxoLayers[i]->getGranularity());
		if (i == 0 || (i != 0 && winNum % 2 == 0)) {
			string sv = to_string(s) + "+" + to_string(winNum);
			string dv = to_string(d) + "+" + to_string(winNum);
			this->auxoLayers[i]->insert(sv, dv, w,auxoMatrixTime);
		}
	}
#else
	uint32_t tt = ceil((double)(t - start_time) / (double)timeslice_len);//run from here
	while(tt > auxoLayers[auxoLayers.size() - 1]->getGranularity())
	{
        AuxoPro* layer = new AuxoPro(auxoLayers[auxoLayers.size()-1]);
		this->auxoLayers.push_back(layer);
	}
	for (uint32_t i = 0; i < auxoLayers.size(); i++) {
		string sv = to_string(s) + "+" + to_string((uint32_t)ceil((double)tt / (double)auxoLayers[i]->getGranularity()));
		string dv = to_string(d) + "+" + to_string((uint32_t)ceil((double)tt / (double)auxoLayers[i]->getGranularity()));
		this->auxoLayers[i]->insert(sv, dv, w,auxoMatrixTime);
	}
	
#endif
}

void AuxoTime::levelInsert(int level, uint32_t s, uint32_t d, weight_type w, time_type t){
	AuxoPro *layer = this->getLayer(level);
	uint32_t tg = layer->getGranularity();
	uint32_t tt = ceil((double)(t - start_time) / (double)timeslice_len);
    double auxoMatrixTime = 0;

#ifdef MEM
	int winNum = ceil((double)tt / (double)tg);
	if (level != 0 && winNum % 2 == 1)
		return;
	else {
		string sv = to_string(s) + "+" + to_string(winNum);
		string dv = to_string(d) + "+" + to_string(winNum);
		layer->insert(sv, dv, w,auxoMatrixTime);
	}
#else
	string sv = to_string(s) + "+" + to_string((uint32_t)ceil((double)tt / (double)tg));
	string dv = to_string(d) + "+" + to_string((uint32_t)ceil((double)tt / (double)tg));
	layer->insert(sv, dv, w,auxoMatrixTime);

#endif
}

#ifdef MEM

// memory improvement
void AuxoTime::secondPowerDecompose(int start, int end, vector<window>& win, int level) {
	int length = end - start + 1;
	int gl = (1 << level);
	if (start % gl == 1) {
		if (end % gl == 0) {		//perfect alignment
			// win[0].number = end / gl;
			// win[0].level = level + 1;
			window temp;
			temp.number = end / gl;
			temp.level = level + 1;
			if ((temp.number & 1) && (temp.level != 1)) {
				window win1;
				win1.level = 1;
				win1.number = start;
				win.push_back(win1);
				secondPowerDecompose(start + 1, end, win, level - 1);
			}
			else {
				win.push_back(temp);
			}
			return;
		}
		else{						//left alignment
			decompose(length, end, 0, win, level);
			return;
		}	
	}

	if (end % gl == 0) {			//right alignment
		decompose(length, start, 1, win, level);
		return;	
	}

	int breakpoint = floor(end / gl) * gl;
	int L1 = breakpoint - start + 1;
	int L2 = end - breakpoint;
	decompose(L1, start, 1, win, level);
	decompose(L2, end, 0, win, level);
	return;
}

void AuxoTime::decompose(int L, int point, int type, vector<window>& win, int curlayer) {
	for (int i = 0, j = 0; i <= curlayer; ++i) {
		if (L >> i == 0)
			break;
		int tmp = ((L >> i) & 0x1) << i;
		if (tmp != 0) {
			//win[j].level = i + 1;
			window temp;
			temp.level = i + 1;
			if (type == 0) {			//left alignment
				//win[j].number = point / pow(2, (win[j].level - 1));
				temp.number = point / (1 << (temp.level - 1));
				if ((temp.number & 1) && (temp.level != 1)) {
					window win1;
					win1.level = 1;
					win1.number = point - (1 << i) + 1;
					win.push_back(win1);
					secondPowerDecompose(win1.number + 1, point, win, i - 1);
				}
				else {
					win.push_back(temp);
				}
				point -= tmp;
			}
			else if (type == 1)	{		//right alignment
				if (j == 0) {
					point += tmp - 1;
					//win[j].number = point / pow(2, (win[j].level - 1));
					//win[j].number = point / pow(2, (win[j].level - 1));
					temp.number = point / (1 << (temp.level - 1));
					win.push_back(temp);
				}
				else {
					point += tmp;
					//win[j].number = point / pow(2, (win[j].level - 1));
					temp.number = point / (1 << (temp.level - 1));
					if ((temp.number & 1) && (temp.level != 1)) {
						window win1;
						win1.level = 1;
						win1.number = point - (1 << i) + 1;
						win.push_back(win1);
						secondPowerDecompose(point - (1 << i) + 2, point, win, i - 1);
					}
					else {
						win.push_back(temp);
					}
				}
				j++;				
			}
		}
	}
	return;
}
#else
void AuxoTime::secondPowerDecompose(int start, int end, vector<window>& win, int level) {
	int length = end - start + 1;
	int gl = (1 << level);
	if (start % gl == 1) {
		if (end % gl == 0) {		//perfect alignment
			// win[0].number = end / gl;
			// win[0].level = level + 1;
			window temp;
			temp.number = end / gl;
			temp.level = level + 1;
			win.push_back(temp);
			return;
		}
		else {						//left alignment
			decompose(length, end, 0, win, level);
			return;
		}	
	}

	if (end % gl == 0) {			//right alignment
		decompose(length, start, 1, win, level);
		return;	
	}

	int breakpoint = floor(end / gl) * gl;
	int L1 = breakpoint - start + 1;
	int L2 = end - breakpoint;
	decompose(L1, start, 1, win, level);
	decompose(L2, end, 0, win, level);
	return;
}

void AuxoTime::decompose(int L, int point, int type, vector<window>& win, int curlayer) {
	for (int i = 0, j = 0; i <= curlayer; ++i) {
		if(L >> i == 0)
			break;
		int tmp = ((L >> i) & 0x1) << i;
		if (tmp != 0) {
			// win[j].level = i + 1;
			window temp;
			temp.level = i + 1;
			if (type == 0) {		//left alignment
				// win[j].number = point / pow(2, (win[j].level - 1));
				temp.number = point / (1 << (temp.level - 1));
				point -= tmp;
			}
			else if (type == 1) {	//right alignment
				if (j == 0) {
					point += tmp - 1;
					// win[j].number = point / pow(2, (win[j].level - 1));
				}
				else {
					point += tmp;
					// win[j].number = point / pow(2, (win[j].level - 1));
				}
				temp.number = point / (1 << (temp.level - 1));
			}
			win.push_back(temp);
			j++;
		}
	}
	return;
}
#endif


uint32_t AuxoTime::edgeQuery(uint32_t s, uint32_t d, time_type start, time_type end) {
	uint32_t result = 0;
    double queryMatrix = 0;
	int length = end - start + 1;
	int level = 0;
	while (length) {
		length = length >> 1;
		level++;
	}
	int gl = (1 << (level - 1));
	// window *win = new window[2 * level];
	// int n = secondPowerDecompose(start, end, win, level-1);
	vector<window> win;
	secondPowerDecompose(start, end, win, level - 1);
	for (int i = 0; i < win.size(); i++) {
		string v1 = to_string(s) + "+" + to_string(win[i].number);
		string v2 = to_string(d) + "+" + to_string(win[i].number);
		result += auxoLayers[win[i].level - 1]->edgeQuery(v1, v2,queryMatrix);
	}
	// delete[] win;
	return result;
}

uint32_t AuxoTime::nodeQuery(uint32_t v, int type, time_type start, time_type end) {//type = 0 represent the src node
	uint32_t result = 0;
    double queryMatrix = 0;
	int length = end - start + 1;
	int level = 0;
	while (length) {
		length = length >> 1;
		level++;
	}
	int gl = (1 << (level - 1));

	vector<window> win;
	secondPowerDecompose(start, end, win, level - 1);
	for (int i = 0; i < win.size(); i++) {
		string v1 = to_string(v) + "+" + to_string(win[i].number);
		result += auxoLayers[win[i].level - 1]->nodeValueQuery(v1, type,queryMatrix);
	}
	// delete[] win;
	return result;
}

bool AuxoTime::reachabilityQuery(uint32_t s, uint32_t d, time_type start, time_type end) {
	cout << "reachabilityQuery(" << s << ", " << d << ", " << start << ", " << end << ")" << endl;
	int length = end - start + 1;
	int level = 0;
    double queryMatrix = 0;
	while (length) {
		length = length >> 1;
		level++;
	}
	int gl = (1 << (level - 1));
	// window *win = new window[2 * level];
	// int n = secondPowerDecompose(start, end, win, level-1);
	vector<window> win;
	secondPowerDecompose(start, end, win, level - 1);
	for (int i = 0; i < win.size(); i++) {
		string v1 = to_string(s) + "+" + to_string(win[i].number);
		string v2 = to_string(d) + "+" + to_string(win[i].number);
		cout << "auxoLayers[" << (win[i].level - 1) << "]->reachabilityQuery(" << v1 << ", " << v2 << ")" << endl;
		if (auxoLayers[win[i].level - 1]->reachQuery(v1, v2,queryMatrix))
			return true;
	}
	// delete[] win;
	return false;
}

time_type AuxoTime::getStartTime() {
	return this->start_time;
}

void AuxoTime::setTimesliceLength(uint32_t timesliceLength) {
	this->timeslice_len = timesliceLength;
}

uint32_t AuxoTime::getTimesliceLength() {
	return this->timeslice_len;
}

uint64 AuxoTime::getMemoryUse(){
	uint64 memorySum = 0;
	for(int i=0;i<auxoLayers.size();i++)
	{
		memorySum += auxoLayers[i]->memoryAllocated1;
		memorySum += auxoLayers[i]->memoryAllocated2;
		memorySum += auxoLayers[i]->memoryAllocated3;
	}
	return memorySum*8;
}

uint64 AuxoTime::memoryAnalysis(){
	uint64 memorySum = 0;
	for(int i=0;i<auxoLayers.size();i++)
	{
		uint64 memorySingle = 0;
		memorySingle += auxoLayers[i]->memoryAllocated1;
		memorySingle += auxoLayers[i]->memoryAllocated2;
		memorySingle += auxoLayers[i]->memoryAllocated3;
		cout<<"layer= "<<i<<" mem= "<<memorySingle*8*1.0/1024/1024/1024<<endl;
		cout<<"mainmatrixnum = "<<auxoLayers[i]->getMatrixNum(auxoLayers[i]->mainTree)<<endl;
		cout<<"deputymatrixnum = "<<auxoLayers[i]->getMatrixNum(auxoLayers[i]->deputyTree)<<endl;
		memorySum+=memorySingle;
	}
	return memorySum*8;

}
uint32_t AuxoTime::getSize()
{
	return auxoLayers.size();
}

void AuxoTime::subgraphQuery(string datasetName, int startTime, int granularityLength, string prefix)
{
	int gran = 50;
	int n = 7;
	int graphNum = 100;
	string outputFileAAE= "./subgraphQuery/result/" + datasetName + "/" + prefix + "aae.txt";
	string outputFileARE= "./subgraphQuery/result/" + datasetName + "/" + prefix + "are.txt";
	string outputFileQuery= "./subgraphQuery/result/" + datasetName + "/" + prefix + "query.txt";
	ofstream ofsAae;
	ofsAae.open(outputFileAAE);
	ofstream ofsAre;
	ofsAre.open(outputFileARE);
	ofstream ofsQuery;
	ofsQuery.open(outputFileQuery);
	for(int i = 0; i < n; i++)
	{
		int edgeNum = gran * (i + 1);
		string inputFileName = "./subgraphQuery/subgraphData/" + datasetName + "/" + to_string(edgeNum) + "edges.txt";
		ifstream ifs;
		ifs.open(inputFileName);
		int testTimeStartPre, testTimeEndPre, testTimeStart, testTimeEnd;
		uint32_t src, dst;
		double areGraph = 0, aaeGraph = 0;
		long long sumTimeGraph = 0;
		while(!ifs.eof())
		{
			ifs>>testTimeStartPre>>testTimeEndPre;
			if(ifs.fail())
				break;
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)granularityLength);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)granularityLength);

			int weightEdgeReal = 0;
			int weightEstimate = 0;
			struct timeval queryGraphStart, queryGraphEnd;
			for(int j = 0; j < edgeNum; j++)
			{
				ifs>>src>>dst;
				weightEdgeReal += getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
				gettimeofday(&queryGraphStart, NULL);
				weightEstimate += this->edgeQuery(src,dst,testTimeStart,testTimeEnd);
				gettimeofday(&queryGraphEnd, NULL);
				sumTimeGraph += (queryGraphEnd.tv_sec - queryGraphStart.tv_sec) * 1000000LL + (queryGraphEnd.tv_usec - queryGraphStart.tv_usec);
			}
			areGraph += abs(weightEstimate - weightEdgeReal)*1.0/weightEdgeReal;
			aaeGraph += abs(weightEstimate - weightEdgeReal);
		}
		ofsAae<<aaeGraph / graphNum<<endl;
		ofsAre<<areGraph / graphNum<<endl;
		ofsQuery<<sumTimeGraph * 1.0 / graphNum<<endl;
	}
}

void AuxoTime::pathQuery(string datasetName, int startTime, int granularityLength, string prefix)
{
	int gran = 1;
	int n = 7;
	int pathNum = 1000;
	string outputFileAae= "./pathQuery/result/" + datasetName + "/" + prefix + "aae.txt";
	string outputFileAre= "./pathQuery/result/" + datasetName + "/" + prefix + "are.txt";
	string outputFileQuery= "./pathQuery/result/" + datasetName + "/" + prefix + "query.txt";
	ofstream ofsAae;
	ofsAae.open(outputFileAae);
	ofstream ofsAre;
	ofsAre.open(outputFileAre);
	ofstream ofsQuery;
	ofsQuery.open(outputFileQuery);
	for(int i = 0; i < n; i++)
	{
		int hopNum = gran * (i + 1);
		string inputFileName = "./pathQuery/pathData/" + datasetName + "/" + to_string(hopNum) + "hops.txt";
		ifstream ifs;
		ifs.open(inputFileName);
		int testTimeStartPre, testTimeEndPre, testTimeStart, testTimeEnd;
		uint32_t src, dst;
		double areGraph = 0, aaeGraph = 0;
		long long sumTimeGraph = 0;
		while(!ifs.eof())
		{
			ifs>>testTimeStartPre>>testTimeEndPre;
			if(ifs.fail())
				break;
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)granularityLength);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)granularityLength);

			int weightEdgeReal = 0;
			int weightEstimate = 0;
			struct timeval queryGraphStart, queryGraphEnd;
			for(int j = 0; j < hopNum; j++)
			{
				ifs>>src>>dst;
				weightEdgeReal += getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
				gettimeofday(&queryGraphStart, NULL);
				weightEstimate += this->edgeQuery(src,dst,testTimeStart,testTimeEnd);
				gettimeofday(&queryGraphEnd, NULL);
				sumTimeGraph += (queryGraphEnd.tv_sec - queryGraphStart.tv_sec) * 1000000LL + (queryGraphEnd.tv_usec - queryGraphStart.tv_usec);
			}
			areGraph += abs(weightEstimate - weightEdgeReal)*1.0/weightEdgeReal;
			aaeGraph += abs(weightEstimate - weightEdgeReal);
		}
		ofsAae<<aaeGraph / pathNum<<endl;
		ofsAre<<areGraph / pathNum<<endl;
		ofsQuery<<sumTimeGraph * 1.0 / pathNum<<endl;
	}
}

void testIrregularExp(string prefix){
	string trainExpPath = "synDataset/train/ex/dataset_a_";
    string testExpPath = "synDataset/test/ex/dataset_a_";
    string exp[6] = {"1.5", "1.8", "2.1", "2.4", "2.7", "3.0"};
    string testEdgeSuf = "_edge_test.txt";
    string testNodeSuf = "_node_test.txt";
	string folder = "./resultSyn/ex/";
	ofstream ofsUpdateTime;
    ofsUpdateTime.open(folder + prefix + "updateTime.txt");
    ofstream ofsMemory;
    ofsMemory.open(folder + prefix + "memory.txt");

    ofstream ofsAaeEdge;
    ofsAaeEdge.open(folder + prefix + "edgeAAE.txt");
    ofstream ofsAreEdge;
    ofsAreEdge.open(folder + prefix + "edgeARE.txt");
    ofstream ofsTimeEdge;
    ofsTimeEdge.open(folder + prefix + "edgeTime.txt");

    ofstream ofsAaeNode;
    ofsAaeNode.open(folder + prefix + "nodeAAE.txt");
    ofstream ofsAreNode;
    ofsAreNode.open(folder + prefix + "nodeARE.txt");
    ofstream ofsTimeNode;
    ofsTimeNode.open(folder + prefix + "nodeTime.txt");
	for(int i = 0; i < 6; i++){
		//清空全局
        tn.clear();
        dstNode.clear();
        srcNode.clear();

		string fileName = trainExpPath + exp[i] + ".txt";
        ifstream ifs;
        ifs.open(fileName);
		int startTime = getDatasetStartTime(fileName);
		updateGroudTruth(fileName,0,startTime,1);
		updateGroudTruth(fileName,1,startTime,1);
		timeval paraInsertStart, paraInsertEnd;
 		gettimeofday( &paraInsertStart, NULL);
		auxoTimeParallelInsert(startTime,1,1,100,16,16,4,4,false,false,fileName);
		gettimeofday( &paraInsertEnd, NULL);
		long long paraInsertAllTime =  (paraInsertEnd.tv_sec - paraInsertStart.tv_sec) * 1000000LL + (paraInsertEnd.tv_usec - paraInsertStart.tv_usec);//us
		ofsUpdateTime<<paraInsertAllTime<<endl;
		ofsMemory<<auxoTimePara->getMemoryUse()*1.0/1024/1024<<endl;

		struct timeval queryStart, queryEnd;
        int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
		// edge test
        long long querySum = 0;
        double areEdge = 0;
        long long aaeEdge = 0;
        ifstream testEdge; testEdge.open(testExpPath + exp[i] + testEdgeSuf);
        int numEdge = 0;
		uint32_t src,dst;
		while(!testEdge.eof()){
			testEdge>>src>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testEdge.fail())
				break;
			
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);
		
			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}

			gettimeofday(&queryStart, NULL);
			int weightEstimate = auxoTimePara->edgeQuery(src,dst,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);

			querySum+=(queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areEdge+=abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
			aaeEdge += abs(weightEstimate-weightEdgeReal);
			numEdge++;
		}
		ofsAaeEdge << aaeEdge * 1.0 / numEdge << endl;
        ofsAreEdge << areEdge / numEdge<<endl;
        ofsTimeEdge << querySum * 1.0 / numEdge<<endl;

		//node test
		querySum = 0;
        double areNode = 0;
        long long aaeNode = 0;
        ifstream testNode; testNode.open(testExpPath + exp[i] + testNodeSuf);
        int numNode = 0;
		while(!testNode.eof()){
			testNode>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testNode.fail())
				break;
		
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);

			int weightDstReal;
			weightDstReal = getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = auxoTimePara->nodeQuery(dst,1,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			
			querySum += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNode+=abs(weightEstimate-weightDstReal)*1.0/weightDstReal;
			aaeNode += abs(weightEstimate-weightDstReal);
			numNode++;
		}
		ofsAaeNode << aaeNode * 1.0 / numNode << endl;
        ofsAreNode << areNode / numNode<<endl;
        ofsTimeNode << querySum * 1.0 / numNode<<endl;
	}
}
void testIrregularVar(string prefix){
	string trainVarPath = "synDataset/train/var/dataset_variance_";
    string testVarPath = "synDataset/test/var/dataset_variance_";
    string var[6] = {"600", "800", "1000", "1200", "1400", "1600"};
    string testEdgeSuf = "_edge_test.txt";
    string testNodeSuf = "_node_test.txt";
	string folder = "./resultSyn/var/";
	ofstream ofsUpdateTime;
    ofsUpdateTime.open(folder + prefix + "updateTime.txt");
    ofstream ofsMemory;
    ofsMemory.open(folder + prefix + "memory.txt");

    ofstream ofsAaeEdge;
    ofsAaeEdge.open(folder + prefix + "edgeAAE.txt");
    ofstream ofsAreEdge;
    ofsAreEdge.open(folder + prefix + "edgeARE.txt");
    ofstream ofsTimeEdge;
    ofsTimeEdge.open(folder + prefix + "edgeTime.txt");

    ofstream ofsAaeNode;
    ofsAaeNode.open(folder + prefix + "nodeAAE.txt");
    ofstream ofsAreNode;
    ofsAreNode.open(folder + prefix + "nodeARE.txt");
    ofstream ofsTimeNode;
    ofsTimeNode.open(folder + prefix + "nodeTime.txt");
	for(int i = 0; i < 6; i++){
		//清空全局
        tn.clear();
        dstNode.clear();
        srcNode.clear();

		string fileName = trainVarPath + var[i] + ".txt";
        ifstream ifs;
        ifs.open(fileName);
		int startTime = getDatasetStartTime(fileName);
		updateGroudTruth(fileName,0,startTime,1);
		updateGroudTruth(fileName,1,startTime,1);
		timeval paraInsertStart, paraInsertEnd;
 		gettimeofday( &paraInsertStart, NULL);
		auxoTimeParallelInsert(startTime,1,1,100,16,16,4,4,false,false,fileName);
		gettimeofday( &paraInsertEnd, NULL);
		long long paraInsertAllTime =  (paraInsertEnd.tv_sec - paraInsertStart.tv_sec) * 1000000LL + (paraInsertEnd.tv_usec - paraInsertStart.tv_usec);//us
		ofsUpdateTime<<paraInsertAllTime<<endl;
		ofsMemory<<auxoTimePara->getMemoryUse()*1.0/1024/1024<<endl;

		struct timeval queryStart, queryEnd;
        int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
		// edge test
        long long querySum = 0;
        double areEdge = 0;
        long long aaeEdge = 0;
        ifstream testEdge; testEdge.open(testVarPath + var[i] + testEdgeSuf);
        int numEdge = 0;
		uint32_t src,dst;
		while(!testEdge.eof()){
			testEdge>>src>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testEdge.fail())
				break;
			
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);
		
			int weightEdgeReal;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}

			gettimeofday(&queryStart, NULL);
			int weightEstimate = auxoTimePara->edgeQuery(src,dst,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);

			querySum+=(queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areEdge+=abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
			aaeEdge += abs(weightEstimate-weightEdgeReal);
			numEdge++;
		}
		ofsAaeEdge << aaeEdge * 1.0 / numEdge << endl;
        ofsAreEdge << areEdge / numEdge<<endl;
        ofsTimeEdge << querySum * 1.0 / numEdge<<endl;

		//node test
		querySum = 0;
        double areNode = 0;
        long long aaeNode = 0;
        ifstream testNode; testNode.open(testVarPath + var[i] + testNodeSuf);
        int numNode = 0;
		while(!testNode.eof()){
			testNode>>dst>>testTimeStartPre>>testTimeEndPre;
			if(testNode.fail())
				break;
		
			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);

			int weightDstReal;
			weightDstReal = getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			int weightEstimate = auxoTimePara->nodeQuery(dst,1,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			
			querySum += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNode+=abs(weightEstimate-weightDstReal)*1.0/weightDstReal;
			aaeNode += abs(weightEstimate-weightDstReal);
			numNode++;
		}
		ofsAaeNode << aaeNode * 1.0 / numNode << endl;
        ofsAreNode << areNode / numNode<<endl;
        ofsTimeNode << querySum * 1.0 / numNode<<endl;
	}
}

void deleteOp(string fileName, int timeStart){
	ifstream ifs;
	ifs.open(fileName);
	if (!ifs.is_open()) {
		cout << "Error in open file, Path = " << fileName << endl;
		return;
	}
	int64_t s, d;
	weight_type w;
	time_type t;
	int datanum = 0;
	while (!ifs.eof()) {
		ifs >> s >> d >> w >> t;
		if(ifs.fail())
			break;
		auxoTimePara->insert(s, d, -1 * w, t);
		datanum++;
	}
	ifs.close();
}

void deletePart(string datasetName, string prefix, time_type startTime,uint32_t granularityLength,uint32_t gl,uint32_t width,uint32_t pNum,uint32_t fingerprintLen,
uint32_t row_addrs,uint32_t col_addrs,bool kick,bool cache_align, string filename){
	string path5 = "./deletePart/" + datasetName + "5.txt";
    string path95 = "./deletePart/" + datasetName + "95.txt";
	// updateGroudTruth(path95, 0, startTime, 1);
	// updateGroudTruth(path95, 1, startTime, 1);
	auxoTimeParallelInsert(startTime,granularityLength,gl,width,pNum,fingerprintLen,row_addrs,col_addrs,kick,cache_align,filename);
	ofstream ofsDeleteTime;
	ofsDeleteTime.open("./deletePart/result/" + datasetName + prefix + "DeleteTime.txt");
	struct timeval deleteStart, deleteEnd;
	long long sumTime = 0;
	gettimeofday(&deleteStart, NULL);
	deleteOp(path5, startTime);
	gettimeofday(&deleteEnd, NULL);
	sumTime += (deleteEnd.tv_sec - deleteStart.tv_sec) * 1000000LL + (deleteEnd.tv_usec - deleteStart.tv_usec);
	ofsDeleteTime << sumTime << endl;
}

void nodeQueryTest(string nodeSrcName, string nodeDstName, string datasetName, int startTime, string prefix, string outputFolder){
	int Lkinds = 7;
	int rangeSelect[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	struct timeval queryStart, queryEnd;
	string folder = outputFolder + prefix;
    ofstream ofsSrcAre, ofsSrcAae, ofsDstAre, ofsDstAae, ofsSrcTime, ofsDstTime;
    ofsSrcAae.open(folder + datasetName + "SrcAae.txt");
    ofsSrcAre.open(folder + datasetName + "SrcAre.txt");
	ofsSrcTime.open(folder + datasetName + "SrcTime.txt");
    ofsDstAae.open(folder + datasetName + "DstAae.txt");
    ofsDstAre.open(folder + datasetName + "DstAre.txt");
	ofsDstTime.open(folder + datasetName + "DstTime.txt");
	for(int i = 0; i < Lkinds; i++){
		string curNodeSrcName = "", curNodeDstName = "";
		curNodeSrcName = nodeSrcName + to_string(rangeSelect[i]) + "src.txt";
		curNodeDstName = nodeDstName + to_string(rangeSelect[i]) + "dst.txt";
		double areNodeSrc = 0,areNodeDst = 0;
		long long aaeNodeSrc = 0, aaeNodeDst = 0;
		int numNodeSrc = 0, numNodeDst = 0;
		long long sumSrcQuery = 0;
		long long sumDstQuery = 0;
		uint32_t src,dst;
		ifstream nodeSrc,nodeDst;
		nodeSrc.open(curNodeSrcName);
		nodeDst.open(curNodeDstName);
		while(!nodeSrc.eof())
		{
			nodeSrc>>src>>testTimeStartPre>>testTimeEndPre;
			if(nodeSrc.fail())
				break;

			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);
			int weightSrcReal,weightEstimate;
			weightSrcReal= getNodeRealValue(src,testTimeStart,testTimeEnd,0);
			if(weightSrcReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			weightEstimate = auxoTimePara->nodeQuery(src,0,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			sumSrcQuery += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNodeSrc += abs(weightEstimate-weightSrcReal)*1.0/weightSrcReal;
			aaeNodeSrc += abs(weightEstimate-weightSrcReal);
			numNodeSrc++;
		}
		nodeSrc.close();

		while(!nodeDst.eof())
		{
			nodeDst>>dst>>testTimeStartPre>>testTimeEndPre;
			if(nodeDst.fail())
				break;

			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);
			int weightDstReal,weightEstimate;
			weightDstReal= getNodeRealValue(dst,testTimeStart,testTimeEnd,1);
			if(weightDstReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			weightEstimate = auxoTimePara->nodeQuery(dst,1,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			sumDstQuery += (queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areNodeDst += abs(weightEstimate-weightDstReal)*1.0/weightDstReal;
			aaeNodeDst += abs(weightEstimate-weightDstReal);
			numNodeDst++;
		}
		nodeDst.close();
		ofsSrcAae << aaeNodeSrc * 1.0 / numNodeSrc << endl;
        ofsSrcAre << areNodeSrc / numNodeSrc << endl;
		ofsSrcTime << sumSrcQuery * 1.0 / numNodeSrc<<endl;
        ofsDstAae << aaeNodeDst * 1.0 / numNodeDst << endl;
        ofsDstAre << areNodeDst / numNodeDst << endl;
		ofsDstTime << sumDstQuery * 1.0 / numNodeDst<<endl;
	}
}
void edgeQueryTest(string edgeName, string datasetName, int startTime, string prefix, string outputFolder){
	int Lkinds = 7;
	int rangeSelect[7] = {10, 100, 1000, 10000, 100000, 1000000, 10000000};
    int testTimeStartPre,testTimeEndPre,testTimeStart,testTimeEnd;
	struct timeval queryStart, queryEnd;
	string folder = outputFolder + prefix;
    ofstream ofsEdgeAre, ofsEdgeAae, ofsEdgeQuery;
    ofsEdgeAae.open(folder + datasetName + "EdgeAae.txt");
    ofsEdgeAre.open(folder + datasetName + "EdgeAre.txt");
	ofsEdgeQuery.open(folder + datasetName + "EdgeTime.txt");
	for(int i = 0; i < Lkinds; i++){
		string curEdgeName = "";
        curEdgeName = edgeName + to_string(rangeSelect[i]) + "edge.txt";
        double areEdge = 0;
        long long aaeEdge = 0;
        int numEdge = 0;
		long long sumQuery = 0;
		uint32_t src,dst;
		ifstream edgeRead;
		edgeRead.open(curEdgeName);
		while(!edgeRead.eof())
		{
			edgeRead>>src>>dst>>testTimeStartPre>>testTimeEndPre;
			if(edgeRead.fail())
				break;

			testTimeStart = ceil((double)(testTimeStartPre - startTime) / (double)1);
			testTimeEnd = ceil((double)(testTimeEndPre - startTime) / (double)1);

			int weightEdgeReal,weightEstimate;
			weightEdgeReal= getEdgeRealValue(src,dst,testTimeStart,testTimeEnd);
			if(weightEdgeReal == 0)
			{
				continue;
			}
			gettimeofday(&queryStart, NULL);
			weightEstimate = auxoTimePara->edgeQuery(src,dst,testTimeStart,testTimeEnd);
			gettimeofday(&queryEnd, NULL);
			sumQuery+=(queryEnd.tv_sec - queryStart.tv_sec) * 1000000LL + (queryEnd.tv_usec - queryStart.tv_usec);
			areEdge += abs(weightEstimate-weightEdgeReal)*1.0/weightEdgeReal;
			aaeEdge += abs(weightEstimate-weightEdgeReal);
			numEdge++;
		}
		ofsEdgeAae << aaeEdge * 1.0 / numEdge << endl;
        ofsEdgeAre << areEdge / numEdge << endl;
		ofsEdgeQuery<< sumQuery * 1.0 / numEdge<<endl;
	}
}
#endif