#include "mallocE.c"


int main()
{


    void * p1 = mallocE(10);
    printf("Allocated p1");
    printMemory();

    void * p2 = mallocE(10);
    printf("Allocated p2");
    printMemory();


    void * p3 = mallocE(10);
    printf("Allocated p3");
    printMemory();


    void * p4 = mallocE(10);
    printf("Allocated p4");
    printMemory();


    freeE(p1);
    printf("Free p1\n");
    printMemory();
    freeE(p2);
    printf("Free p2\n");
    printMemory();
    freeE(p4);
    printf("Free p4\n");
    printMemory();
    freeE(p3);
    printf("Free p3\n");
    printMemory();
    delete();
    return 1; 
}