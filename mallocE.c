#include "mallocE.h"
#include <stdio.h>
#include <sys/mman.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>


#define FLAG_FREE (1u << 0)
#define HEADER_SIZE sizeof(size_t)
#define FOOTER_SIZE sizeof(size_t)

bool init = false;
void * start = nullptr; 
const size_t heap_size = 64; 

void printAddressBinaryContent(void *ptr) {
    size_t * addr = (size_t *) ptr;
    
    // For 64-bit systems (adjust for 32-bit if needed)
    for (int i = 8*sizeof(size_t)-1; i >= 0; i--) {
        printf("%d", (int)(*addr >> i) & 1);
        if (i%8 == 0) printf(" ");
    }
    printf("\t(%#lx)\n\n", *addr);
}

bool isAllocated(void *p)
{
    size_t * pS = ( size_t*)p; 
    bool isAllocated = *pS & ~0xFE;
    
    return !isAllocated;
}
size_t getBlockSize(void *p)
{
    size_t * pS = ( size_t*)p; 
    size_t blockSize = *pS & ~0x0F;
    
    return blockSize;
}
void* getFooter(void *p){
    size_t * pS = ( size_t*)p;
    size_t bS  = getBlockSize(p);
    return (void *) (pS+bS-1);
}

void printHF(void *p){
    //print header
    printf("\nHeader: ");
    printAddressBinaryContent(p);

    void *pf = getFooter(p);
    printf("\nFooter: ");
    printAddressBinaryContent(pf);

    printf("\n\n");
}

void setHeader(void * p, size_t size, bool free)
{
    size_t * pS = ( size_t*)p;
    if (free)
    {
        *pS = size | FLAG_FREE;
    }else{
        *pS = size ;
    }
}

void setFooter(void * p, size_t size, bool free)
{
    size_t * pS = (size_t *)p;
    if (free)
    {
        *(pS + (size - 1)) = size | FLAG_FREE;
    }else{
        *(pS + size - 1) = size;
    }
}
//combine?
void setFooter2(void * p, size_t cSize,  size_t nSize, bool free)
{
    size_t * pS = (size_t *)p;
    if (free)
    {
        *(pS + (cSize - 1)) = nSize | FLAG_FREE;
    }else{
        *(pS + cSize - 1) = nSize;
    }
}

void * getPrev(void *p)
{
    //need to check boundaries
    size_t * pS = (size_t*)p;
    pS--;
    uintptr_t ip = (uintptr_t)p;
    uintptr_t is = (uintptr_t)start;
    if (ip < is) { 
        return nullptr;
     } 
    return (void *) pS;
}

void * getNext(void *p)
{
    //boundary check
    size_t * pS = (size_t*)p;
    size_t bS = getBlockSize(p);
    void * next = (void *) (pS + bS);
    uintptr_t ip = (uintptr_t)next;
    uintptr_t is = (uintptr_t) (pS + heap_size);
    if (ip > is) { 
        return nullptr;
     }
    return next; 
}
size_t getPaddedBlockSize(size_t req)
{
    size_t nBS=  (16 - (req + HEADER_SIZE +FOOTER_SIZE)%16) + (req + HEADER_SIZE +FOOTER_SIZE);// fix
    return nBS; 
}
// finds the first free block with at least req free bytes
void * findFree(size_t req, size_t * pos)
{
    size_t * pS = (size_t*)start;
    size_t posT = 0; 
    while(posT < heap_size) // you cant do this. 
    {
        void * pT = (void*) pS; 
        size_t bS = getBlockSize(pT);
        if (bS >= getPaddedBlockSize(req) && !isAllocated(pT))
        {
            *pos = posT; 
            return pT;
        }
        pS+=bS;
        posT+=bS; 
    }
}



bool allocate(void *p, size_t req)
{
    printf("Alllocate %ld\n", req);
    size_t bS = getBlockSize(p);
     printf("BS:  %ld\n", bS);
    if (bS<req)//should not fail silently
        return false; 
    size_t nBS= getPaddedBlockSize(req);
    printf("Padded BS:  %ld\n", nBS);
    if (nBS>bS) // should not fail silently
        return false; 
    else if(nBS == bS)
    {
        setHeader(p, nBS, 0);
        setFooter(p, nBS, 0);
        return true; 
    }else{
        setHeader(p, nBS, 0);
        setFooter2(p, nBS, nBS, 0);

        size_t nFBS = bS - nBS;
        size_t * pS = (size_t*)p;
        setHeader((void *) (p + nBS+1), nFBS, 1);
        setFooter2(p, nBS+1, nFBS, 1);
        return true; 
    }

}

void printMemory()
{
    size_t * pS = (size_t*)start;
    size_t tV=0;
    while(tV < heap_size){ 
        size_t bS = getBlockSize((void *)pS);
        size_t add =0; 
        printf("Block Size: %ld tV: %ld\n", bS, tV);
        if(!bS)
            return;
        while(add<bS)
        {
            if(add==0)
            {
                printf("(h) (%p) (%ld) ", (pS+add), tV);
            }else if(add == (bS-1))
            {
                printf("(f) (%p) (%ld) ", (pS+add), tV);
            }else{
                printf("    (%p) (%ld) ", (pS+add), tV);
            }
            
            printAddressBinaryContent((void *)(pS +add));
            add+=1;
            tV+=1;
        }
        pS+=bS;
    }
}
bool initE()
{
    if (start==nullptr)
    {
        start = mmap(NULL, heap_size * sizeof(size_t), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        if (start == MAP_FAILED)
        {
            fprintf(stderr, "mmap failed: %s (errno=%d)\n", strerror(errno), errno);

            return false; 
        };
        setHeader(start, heap_size, 1);
        setFooter(start, heap_size, 1);
    }
    return true;
}

void * mallocE(size_t req)
{
    if(!init){
        init = initE();
        printMemory();
    }
    size_t pos = 0; 
    void *p = findFree(req, &pos);
    if (p == nullptr)
    {
        printf("No suitable block was found");
        return nullptr;
    }
    if (isAllocated(p))
        return nullptr; 
    
    if (allocate(p, req))
    {
        printf("succesfull allocation\n");
        printMemory();
        return p;
    }
    
        

    return nullptr;
}

void freeE(void * p)
{
    if(!isAllocated(p))
    {
        printf("\nI am not allocated, cant free\n");
        // print something
        return;
    }

    // how can i tell if prev/next are in bound? 
    // well its an address can i check if it belongs to an interval. 
    // if prev < start -> out of bounds
    // if next + getBlockSize(start) -> out of bounds. 
    void * prev = getPrev(p);
    void * next = getNext(p);

    // N: nullptr, A: allocated, F: free
    //
    //      |-----|-----|-----|-----|-----|-----|-----|-----|-----|
    // prev |  N  |  N  |  N  |  A  |  A  |  A  |  F  |  F  |  F  |
    //      |-----|-----|-----|-----|-----|-----|-----|-----|-----|
    // next |  N  |  A  |  F  |  N  |  A  |  F  |  N  |  A  |  F  |
    //      |-----|-----|-----|-----|-----|-----|-----|-----|-----|
    //      | C1  | C1  | C3  | C1  | C1  | C3  | C2  | C2  | C4  |


    // C1
    if((prev == nullptr || isAllocated(prev)) &&  (next == nullptr || isAllocated(next)))
    {
        setHeader(p, getBlockSize(p), 0);
        setFooter(p, getBlockSize(p), 0);
        return; 
    }
    // C2
    if( (prev != nullptr && !isAllocated(prev)) &&  (next == nullptr || isAllocated(next)))
    {
        size_t nBS = getBlockSize(prev) + getBlockSize(p);
        setHeader(prev, nBS, 0);
        setFooter2(p, getBlockSize(p), nBS, 0);
        return; 
    }
    // C3
    if((prev == nullptr || isAllocated(prev)) &&  (next != nullptr && !isAllocated(next)))
    {
        size_t nBS = getBlockSize(p) + getBlockSize(next);
        setHeader(p, nBS, 0);
        setFooter2(next, getBlockSize(next), nBS, 0);
        return; 
    }
    // C4
    if((prev != nullptr &&  !isAllocated(prev)) &&  (next != nullptr && !isAllocated(next)))
    {
        size_t nBS = getBlockSize(prev) + getBlockSize(p) + getBlockSize(next);
        setHeader(prev, nBS, 0);
        setFooter2(next, getBlockSize(next), nBS, 0);
        return; 
    }
    return; 
}

void delete()
{
    if (initE)
    {
        munmap(start, heap_size);
    }
}