/*
 * dynamic_allocator.c
 *
 *  Created on: Sep 21, 2023
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"
#include "../inc/syscall.h"
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//==================================
//==================================
// [1] GET PAGE VA:
//==================================
__inline__ uint32 to_page_va(struct PageInfoElement *ptrPageInfo)
{
	if (ptrPageInfo < &pageBlockInfoArr[0] || ptrPageInfo >= &pageBlockInfoArr[DYN_ALLOC_MAX_SIZE/PAGE_SIZE])
			panic("to_page_va called with invalid pageInfoPtr");
	//Get start VA of the page from the corresponding Page Info pointer
	int idxInPageInfoArr = (ptrPageInfo - pageBlockInfoArr);
	return dynAllocStart + (idxInPageInfoArr << PGSHIFT);
}

//==================================
// [2] GET PAGE INFO OF PAGE VA:
//==================================
__inline__ struct PageInfoElement * to_page_info(uint32 va)
{
	int idxInPageInfoArr = (va - dynAllocStart) >> PGSHIFT;
	if (idxInPageInfoArr < 0 || idxInPageInfoArr >= DYN_ALLOC_MAX_SIZE/PAGE_SIZE)
		panic("to_page_info called with invalid pa");
	return &pageBlockInfoArr[idxInPageInfoArr];
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//==================================
// [1] INITIALIZE DYNAMIC ALLOCATOR:
//==================================
bool is_initialized = 0;
void initialize_dynamic_allocator(uint32 daStart, uint32 daEnd)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert(daEnd <= daStart + DYN_ALLOC_MAX_SIZE);
		is_initialized = 1;
	}
	//==================================================================================
	//==================================================================================
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #1 initialize_dynamic_allocator
	//Your code is here
    dynAllocStart = ROUNDDOWN(daStart, PAGE_SIZE);
    dynAllocEnd   = ROUNDUP(daEnd, PAGE_SIZE);
	int numOfPages = (dynAllocEnd - dynAllocStart) / PAGE_SIZE;
	LIST_INIT(&freePagesList);


	for(int i = 0 ; i < numOfPages ;i++){
		pageBlockInfoArr[i].block_size = 0;
		pageBlockInfoArr[i].num_of_free_blocks = 0;
	    pageBlockInfoArr[i].prev_next_info.le_prev = NULL;
	    pageBlockInfoArr[i].prev_next_info.le_next = NULL;
		LIST_INSERT_TAIL(&freePagesList, &pageBlockInfoArr[i]);
	}


	for(int i = 0 ; i < LOG2_MAX_SIZE - LOG2_MIN_SIZE + 1 ; i++){
		LIST_INIT(&freeBlockLists[i]);
	}
	//Comment the following line
	//panic("initialize_dynamic_allocator() Not implemented yet");

}

//===========================
// [2] GET BLOCK SIZE:
//===========================
__inline__ uint32 get_block_size(void *va)
{
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #2 get_block_size
	//Your code is here
	assert((uint32)va <= dynAllocEnd && (uint32) va >= dynAllocStart);
	uint32 pageNum = ((uint32)va - dynAllocStart) / PAGE_SIZE;
	uint32 blockSize = pageBlockInfoArr[pageNum].block_size;
	return blockSize;
	//Comment the following line
	//panic("get_block_size() Not implemented yet");
}

//===========================
// 3) ALLOCATE BLOCK:
//===========================
void *alloc_block(uint32 size)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert(size <= DYN_ALLOC_MAX_BLOCK_SIZE);
	}
	//==================================================================================
	//==================================================================================
	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #3 alloc_block
	//Your code is here
	while(1){
		if (size == 0){
			    return NULL;
			}
			uint32 sizePowOfTwo = 8;
			uint32 index = 0;
			if (size > 8) {
			    uint32 p = 1;
			    while (p < size){
			        p <<= 1;
			    }
			    sizePowOfTwo = p;
			    uint32 n = sizePowOfTwo;
			    while (n > 8) {
			        n >>= 1;
			        index++;
			    }
			}
				if(LIST_SIZE(&freeBlockLists[index]) > 0){
					struct BlockElement *freeBlock = LIST_FIRST(&freeBlockLists[index]);
					LIST_REMOVE(&freeBlockLists[index], freeBlock);
					uint32 pageNum = ((uint32)freeBlock - dynAllocStart) / PAGE_SIZE;
					pageBlockInfoArr[pageNum].num_of_free_blocks--;
					return (void*) freeBlock;
				}
				else if(LIST_SIZE(&freePagesList) > 0){
					struct PageInfoElement *freePage = LIST_FIRST(&freePagesList);
					LIST_REMOVE(&freePagesList, freePage);
					uint32 pageStartVa = to_page_va(freePage);
					get_page((void*)pageStartVa);
			for(uint32 offset = 0; offset < PAGE_SIZE; offset+=sizePowOfTwo){
						uint32 blockAddress = pageStartVa + offset;
						struct BlockElement *newBlock = (struct BlockElement*) blockAddress;
						LIST_INSERT_TAIL(&freeBlockLists[index], newBlock);
					}
					freePage->block_size = sizePowOfTwo;
					struct BlockElement *block = LIST_FIRST(&freeBlockLists[index]);
					LIST_REMOVE(&freeBlockLists[index], block);
					freePage->num_of_free_blocks = (PAGE_SIZE / sizePowOfTwo) - 1;
					return (void*)block;

				}
				else{
					for(int i = index+1 ; i<LOG2_MAX_SIZE - LOG2_MIN_SIZE; i++){
						if(LIST_SIZE(&freeBlockLists[i])>0){
							struct BlockElement *freeBlock = LIST_FIRST(&freeBlockLists[i]);
							LIST_REMOVE(&freeBlockLists[i], freeBlock);
							uint32 pageNum = ((uint32)freeBlock - dynAllocStart) / PAGE_SIZE;
							pageBlockInfoArr[pageNum].num_of_free_blocks--;
							return (void*) freeBlock;
						}
					}
				}
				#ifdef FOS_KERNEL
					block_process();
				#else
					sys_block_process();
				#endif
	}

//		panic("No Free Blocks!");
	//TODO: [PROJECT'25.BONUS#1] DYNAMIC ALLOCATOR - block if no free block
	//Comment the following line
	//panic("alloc_block() Not implemented yet");
}




//===========================
// [4] FREE BLOCK:
//===========================
void free_block(void *va)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		assert((uint32)va >= dynAllocStart && (uint32)va < dynAllocEnd);
	}
	//==================================================================================
	//==================================================================================

	//TODO: [PROJECT'25.GM#1] DYNAMIC ALLOCATOR - #4 free_block
	//Your code is here
	uint32 pageNum = ((uint32)va - dynAllocStart) / PAGE_SIZE;
	uint32 sizePowOfTwo = get_block_size(va);
	uint32 index = 0;
	uint32 n = sizePowOfTwo;
	while (n > 8) {
	     n >>= 1;
	     index++;
	  }
	pageBlockInfoArr[pageNum].num_of_free_blocks++;
	if (pageBlockInfoArr[pageNum].num_of_free_blocks == (PAGE_SIZE /sizePowOfTwo)){
		pageBlockInfoArr[pageNum].num_of_free_blocks = 0;
		pageBlockInfoArr[pageNum].block_size = 0;
		LIST_INSERT_TAIL(&freePagesList, &pageBlockInfoArr[pageNum]);
		uint32 pageStartVa = dynAllocStart + (pageNum * PAGE_SIZE);
		uint32 pageEndVa = pageStartVa + PAGE_SIZE;
		struct BlockElement *block;
		LIST_FOREACH_SAFE(block, &freeBlockLists[index], BlockElement){
			uint32 blockVa = (uint32) block;
			if(blockVa >= pageStartVa && blockVa < pageEndVa){
				LIST_REMOVE(&freeBlockLists[index], block);
			}
		}
//		LIST_INIT(&freeBlockLists[index]);//problem here
		return_page(va);
	}
	else{
		LIST_INSERT_TAIL(&freeBlockLists[index], (struct BlockElement*)va);
	}
#ifdef FOS_KERNEL
	unblock_process();
#else
	sys_unblock_process();
#endif
	//Comment the following line
	//panic("free_block() Not implemented yet");
}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//

//===========================
// [1] REALLOCATE BLOCK:
//===========================
void *realloc_block(void* va, uint32 new_size)
{
	//TODO: [PROJECT'25.BONUS#2] KERNEL REALLOC - realloc_block
	//Your code is here
	if(va == NULL){
		return alloc_block(new_size);
	}
	if(new_size == 0){
		free_block(va);
		return NULL;
	}
	if((uint32)va <= dynAllocStart || (uint32)va >= dynAllocEnd){
		return NULL;
	}
	uint32 oldSize = get_block_size(va);
	char *oldBlock = (char*) va;
	char *newBlock = (char*) alloc_block(new_size);
	if(newBlock == NULL){
		return NULL;
	}
	uint32 copyData = 0;
	if(new_size <= oldSize){
		copyData = new_size;
	}
	else{
		copyData = oldSize;
	}
	for(uint32 i = 0; i < copyData; i++){
		newBlock[i] = oldBlock[i];
	}
	free_block(va);
	return newBlock;
	//Comment the following line
//	panic("realloc_block() Not implemented yet");
}
