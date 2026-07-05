A malloc/free reimplementation using an implicit free list over a fixed-size heap, built to learn virtual memory. 

## How it works  
- **Blocks**: blocks are composed of headers and footers, used to navigate (forward and backwards) the heap, and the payload, which is the actual data. The header and footer contain the block size and an indication bit used to determine if the block is allocated or free. The block size is at least 16 bytes (8 for header, 8 for footer) and has to be a multiple of 16, to align with access patterns of any data type.
- **Allocate**: allocating n bytes works in the following manner: 
    1. Traverse the list of blocks. 
    2. Find the first block that is at least n bytes + header + footer + padding for alignment.
    3. Place header and footer for the allocated block and the split off block. 
- **Free**: freeing consists of essentially toggling the free bit in the header to 1. The complication arises when we want to coalesce this freed block with its free neighbors and create one big free block. We can have the following scenarios: 
    - **Case 1**: Both neighbors are allocated or null. **Result**: Toggle header/footer free bit to 1. 
    - **Case 2**: Previous block is free and not null and next neighbor is allocated or null. **Result**: Coalesce previous block and current block. 
    - **Case 3**: Next block is free and not null and previous neighbor is allocated or null. **Result**: Coalesce current block and next block. 
    - **Case 4**: Both previous and next block are free and not null. **Result**: Coalesce all three blocks. 

## Note
This implementation was written without AI assistance.


## Reference
This project is based on concepts from *Computer Systems: A Programmer's 
Perspective* (CS:APP), Bryant & O'Hallaron, Chapter 9 (Virtual Memory), 
particularly the sections on dynamic memory allocation.
