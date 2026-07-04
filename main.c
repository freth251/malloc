#include "mallocE.c"


int main()
{
    void * p = mallocE(10);
    //p = mallocE(10);
    printf("\ni got %p\n", p);
    freeE(p);
    printMemory();

    delete();
    return 1; 
}