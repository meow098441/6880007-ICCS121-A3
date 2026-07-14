#include "cacheSim.h"

#define BLOCK_SIZE 16
#define L1_SETS 2
#define L1_WAYS 2
#define L2_SETS 4
#define L2_WAYS 4

static int L1_valid[L1_SETS][L1_WAYS];
static int L2_valid[L2_SETS][L2_WAYS];

static u_int32_t fifoCounter = 0;

static int pickWayL1(unsigned int set);
static int pickWayL2(unsigned int set);
static void loadIntoL2(u_int32_t blockAddr);
static void loadIntoL1(u_int32_t blockAddr);
static void ensureLoaded(u_int32_t address);
static unsigned char readByteL1(u_int32_t address);
static void writeByte(u_int32_t address, unsigned char value);

void init_DRAM()
{
	unsigned int i=0;
	DRAM = malloc(sizeof(char) * DRAM_SIZE);
	for(i=0;i<DRAM_SIZE/4;i++)
	{
		*((unsigned int*)DRAM+i) = i;
	}
}

void printCache()
{
	int i,j,k;
	printf("===== L1 Cache Content =====\n");
	for(i=0;i<2;i++)
	{
		printf("Set %d :", i);
		for(j=0;j<2;j++)
		{
			printf(" {(TAG: 0x%x)", (unsigned int)(L1_cache[i][j].tag));
			for(k=0;k<16;k++)
				printf(" 0x%x,", (unsigned int)(L1_cache[i][j].data[k]));
			printf(" |");
		}
		printf("\n");
	}
	printf("===== L2 Cache Content =====\n");
	for(i=0;i<4;i++)
	{
		printf("Set %d :", i);
		for(j=0;j<4;j++)
		{
			printf(" {(TAG: 0x%x)", (unsigned int)(L2_cache[i][j].tag));
			for(k=0;k<16;k++)
				printf(" 0x%x,", (unsigned int)(L2_cache[i][j].data[k]));
			printf(" |");
		}
		printf("\n");
	}
}

u_int32_t read_fifo(u_int32_t address)
{

	u_int32_t result = 0;
	int i;
	for (i = 0; i < 4; i++) {
		u_int32_t a = address + i;
		ensureLoaded(a);
		result |= ((u_int32_t) readByteL1(a)) << (8 * i);
	}
	return result;
}

unsigned int getL1SetID(u_int32_t address)
{

	return (address >> 4) & 0x1;
}

unsigned int getL2SetID(u_int32_t address)
{

	return (address >> 4) & 0x3;
}

unsigned int getL1Tag(u_int32_t address)
{

	return address >> 5;
}

unsigned int getL2Tag(u_int32_t address)
{

	return address >> 6;
}

int L1lookup(u_int32_t address)
{
	unsigned int set = getL1SetID(address);
	unsigned int tag = getL1Tag(address);
	int way;
	for (way = 0; way < L1_WAYS; way++) {
		if (L1_valid[set][way] && L1_cache[set][way].tag == tag)
			return 1;
	}
	return 0;
}

int L2lookup(u_int32_t address)
{
	unsigned int set = getL2SetID(address);
	unsigned int tag = getL2Tag(address);
	int way;
	for (way = 0; way < L2_WAYS; way++) {
		if (L2_valid[set][way] && L2_cache[set][way].tag == tag)
			return 1;
	}
	return 0;
}

static int pickWayL1(unsigned int set)
{
	int way, oldest = 0;
	for (way = 0; way < L1_WAYS; way++)
		if (!L1_valid[set][way]) return way;
	for (way = 1; way < L1_WAYS; way++)
		if (L1_cache[set][way].timeStamp < L1_cache[set][oldest].timeStamp)
			oldest = way;
	return oldest;
}

static int pickWayL2(unsigned int set)
{
	int way, oldest = 0;
	for (way = 0; way < L2_WAYS; way++)
		if (!L2_valid[set][way]) return way;
	for (way = 1; way < L2_WAYS; way++)
		if (L2_cache[set][way].timeStamp < L2_cache[set][oldest].timeStamp)
			oldest = way;
	return oldest;
}

static void loadIntoL2(u_int32_t blockAddr)
{
	unsigned int set = getL2SetID(blockAddr);
	unsigned int tag = getL2Tag(blockAddr);
	int way = pickWayL2(set);
	int i;
	for (i = 0; i < BLOCK_SIZE; i++)
		L2_cache[set][way].data[i] = DRAM[blockAddr + i];
	L2_cache[set][way].tag = tag;
	L2_cache[set][way].timeStamp = fifoCounter++;
	L2_valid[set][way] = 1;
}

static void loadIntoL1(u_int32_t blockAddr)
{
	unsigned int l2set = getL2SetID(blockAddr);
	unsigned int l2tag = getL2Tag(blockAddr);
	unsigned int l1set = getL1SetID(blockAddr);
	unsigned int l1tag = getL1Tag(blockAddr);
	int w2, w1, i;
	for (w2 = 0; w2 < L2_WAYS; w2++)
		if (L2_valid[l2set][w2] && L2_cache[l2set][w2].tag == l2tag) break;
	w1 = pickWayL1(l1set);
	for (i = 0; i < BLOCK_SIZE; i++)
		L1_cache[l1set][w1].data[i] = L2_cache[l2set][w2].data[i];
	L1_cache[l1set][w1].tag = l1tag;
	L1_cache[l1set][w1].timeStamp = fifoCounter++;
	L1_valid[l1set][w1] = 1;
}

static void ensureLoaded(u_int32_t address)
{
	u_int32_t blockAddr = address & ~((u_int32_t)(BLOCK_SIZE - 1));
	if (!L1lookup(address)) {
		if (!L2lookup(address))
			loadIntoL2(blockAddr);
		loadIntoL1(blockAddr);
	}
}

static unsigned char readByteL1(u_int32_t address)
{
	unsigned int set = getL1SetID(address);
	unsigned int tag = getL1Tag(address);
	int off = address & (BLOCK_SIZE - 1);
	int way;
	for (way = 0; way < L1_WAYS; way++)
		if (L1_valid[set][way] && L1_cache[set][way].tag == tag)
			return L1_cache[set][way].data[off];
	return 0; 
}

static void writeByte(u_int32_t address, unsigned char value)
{
	unsigned int l1set = getL1SetID(address), l1tag = getL1Tag(address);
	unsigned int l2set = getL2SetID(address), l2tag = getL2Tag(address);
	int off = address & (BLOCK_SIZE - 1);
	int way;
	for (way = 0; way < L1_WAYS; way++)
		if (L1_valid[l1set][way] && L1_cache[l1set][way].tag == l1tag)
			L1_cache[l1set][way].data[off] = value;
	for (way = 0; way < L2_WAYS; way++)
		if (L2_valid[l2set][way] && L2_cache[l2set][way].tag == l2tag)
			L2_cache[l2set][way].data[off] = value;
	DRAM[address] = value;
}

void write(u_int32_t address, u_int32_t data)
{

	int i;
	for (i = 0; i < 4; i++) {
		u_int32_t a = address + i;
		unsigned char b = (unsigned char) ((data >> (8 * i)) & 0xFF);
		ensureLoaded(a);
		writeByte(a, b);
	}
}

int main()
{
	init_DRAM();
	cacheAccess buffer;
	int timeTaken=0;
	FILE *trace = fopen("input.trace","r");
	int L1hit = 0;
	int L2hit = 0;
	cycles = 0;
	while(!feof(trace))
	{
		fscanf(trace,"%d %x %x", &buffer.readWrite, &buffer.address, &buffer.data);
		printf("Processing the request for [R/W] = %d, Address = %x, data = %x\n", buffer.readWrite, buffer.address, buffer.data);

		if(L1lookup(buffer.address))
		{
			timeTaken = 1;
			L1hit++;
		}
		else if(L2lookup(buffer.address))
		{
			L2hit++;
			timeTaken = 5;
		}
		else timeTaken = 50;
		if (buffer.readWrite) write(buffer.address, buffer.data);
		else read_fifo(buffer.address);
		cycles+=timeTaken;
	}
	printCache();
	printf("Total cycles used = %ld\nL1 hits = %d, L2 hits = %d", cycles, L1hit, L2hit);
	fclose(trace);
	free(DRAM);
	return 0;
}

