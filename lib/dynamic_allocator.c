/*
 * dynamic_allocator.c
 *
 *  Created on: Sep 21, 2023
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"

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

	int pageNum = ((uint32)va - dynAllocStart) / PAGE_SIZE;
	int blockSize = pageBlockInfoArr[pageNum].block_size;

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
//	if(size == 0){
//			return NULL;
//		}
//		uint32 index = 0;
//		uint32 sizePowOfTwo;
//
//		// round up to nearest power of two, minimum 8
//		if (size <= 8) {
//			sizePowOfTwo = 8;
//			index = 0;
//		} else {
//			uint32 p = 1;
//			while (p < size)
//				p <<= 1;
//			sizePowOfTwo = p;
//
//			uint32 log = 0;
//			uint32 n = sizePowOfTwo;
//			while (n > 8) {
//				n >>= 1;
//				log++;
//			}
//			index = log; // 0 => 8B, 1 => 16B, etc.
//		}
//	//	if (sizePowOfTwo < 8)
//	//	    sizePowOfTwo = 8;
//	//	if (sizePowOfTwo < sizeof(int))
//	//	    sizePowOfTwo = sizeof(int);
//
//		if(LIST_SIZE(&freeBlockLists[index]) > 0){
//	//		cprintf("testing if it comes twice");
//			struct BlockElement *block = LIST_FIRST(&freeBlockLists[index]);
//			cprintf("1");
//			LIST_REMOVE(&freeBlockLists[index], block);
//			cprintf("2");
//	//		cprintf("%x",LIST_FIRST(&freeBlockLists[index]));
//			uint32 pageVa = ROUNDDOWN((uint32)block, PAGE_SIZE);
//			uint32 pageNum = (pageVa - dynAllocStart) / PAGE_SIZE;
//
//	//		uint32 pageNum = ((uint32)block - dynAllocStart) / (uint32)PAGE_SIZE;
//			pageBlockInfoArr[pageNum].num_of_free_blocks--;
//			//this is for free not alloc
//	//		uint32 checkFree = PAGE_SIZE / pageBlockInfoArr[pageNum].block_size;
//	//		if(pageBlockInfoArr[pageNum].num_of_free_blocks == checkFree ){
//	//			uint32 pageVa = to_page_va(&pageBlockInfoArr[pageNum]);
//	//			pageBlockInfoArr[pageNum].block_size = 0;
//	//			pageBlockInfoArr[pageNum].num_of_free_blocks = 0;
//	//			LIST_INSERT_TAIL(&freePagesList , &pageBlockInfoArr[pageNum]);
//	//			return_page((void*)pageVa);
//	//
//	//		}
//
//
//	//		cprintf("Removing %x prev=%x next=%x\n", block, LIST_PREV(block), LIST_NEXT(block));
//
//			return (void*)block;
//
//		}
//		else{
//			if(LIST_SIZE(&freePagesList) > 0){
//				struct PageInfoElement *page = LIST_FIRST(&freePagesList);
//				uint32 startVaOfPage = to_page_va(page);
//				get_page((void*)startVaOfPage);
//				cprintf("fuck fuck %x\n%x",page,startVaOfPage);
////				return (void*)page;
//	//			cprintf("%x",startVaOfPage);
//	//			return NULL;
//	//			int test = get_page((void*)startVaOfPage);
//	//			cprintf("1- %d\n",test);
//	//			if(test == 0){
//					LIST_REMOVE(&freePagesList, page);
//	//				cprintf("2- %d\n",test);
//	//				cprintf("Splitting page VA: %x\n", startVaOfPage);
//	//				cprintf("%d\n",sizePowOfTwo);
//	//				cprintf("%d\n%d",size, sizePowOfTwo);
//
//					for(uint32 offset = 0; offset + sizePowOfTwo <= PAGE_SIZE; offset = offset + sizePowOfTwo){
//									uint32 blockAddr = startVaOfPage + offset;
//	//								cprintf("Block VA: %x\n", blockAddr);
//									struct BlockElement *newBlock = (struct BlockElement*)(startVaOfPage + offset);
//									newBlock->prev_next_info.le_prev = NULL;
//									newBlock->prev_next_info.le_next = NULL;
//	//								cprintf("Block bytes: %02x %02x %02x %02x\n", ((uint8*)newBlock)[0], ((uint8*)newBlock)[1], ((uint8*)newBlock)[2], ((uint8*)newBlock)[3]);
//									LIST_INSERT_TAIL(&freeBlockLists[index], newBlock);
//	//								struct BlockElement * lastElem = LIST_LAST(&freeBlockLists[index]);
//	//								lastElem->prev_next_info.le_next = newBlock;
//	//								newBlock->prev_next_info.le_prev = lastElem;
//								}
//	//							cprintf("maybe here");
//								page->block_size = sizePowOfTwo;
//	//							cprintf("maybe here 2");
//								page->num_of_free_blocks = PAGE_SIZE / sizePowOfTwo;
//	//							cprintf("maybe here 3");
//
//	//							cprintf("maybe here 4");
//
//								struct BlockElement *block = LIST_FIRST(&freeBlockLists[index]);
//								cprintf("3");
//								LIST_REMOVE(&freeBlockLists[index], block);
//								cprintf("4");
//								page->num_of_free_blocks--;
//								return (void*)block;
//
//	//							return alloc_block(size);
//
//	//						}
//	//			else{
//	//				cprintf("3- %d\n",test);
//	//				return NULL;
//	//			}
//
//			}
//
//			else{
//				return NULL;
//			}
//		}
//		return NULL;




//	struct BlockElement* block = LIST_LAST(&freeBlockLists[index]);
//	if(block != NULL){
//		LIST_REMOVE(&freeBlockLists[index], block);
//		int numOfPages = (dynAllocEnd - dynAllocStart) / PAGE_SIZE;
//		for(int i = 0 ; i < numOfPages ;i++){//can be better using address of block to know page number
//				if(pageBlockInfoArr[i].block_size == log){
//					pageBlockInfoArr[i].num_of_free_blocks--;
//					break;
//				}
//			}
//		int pageNum = ((uint32)block - dynAllocStart) / PAGE_SIZE;
//		pageBlockInfoArr[pageNum].num_of_free_blocks--;

//		return (void*)block;
//	}
//	cprintf("Value of n is: %d\n", size);
//	cprintf("No free block available");
//	else{
//		if(LIST_SIZE(&freePagesList) > 0){
//			struct PageInfoElement *freePage = LIST_LAST(&freePagesList);
//			LIST_REMOVE(&freePagesList, freePage);
//			uint32  pageVa = to_page_va(freePage);
//			int block_size = 1 << (class_index + LOG2_MIN_SIZE);
//			for(int offset = 0; offset < PAGE_SIZE; offset += block_size) {
//			    struct BlockElement* new_block = (struct BlockElement*)(pageVa + offset);
//			    LIST_INSERT_TAIL(&freeBlockLists[class_index], new_block);
//			}
//			freePage->block_size = block_size;
//			freePage->num_of_free_blocks = PAGE_SIZE / block_size;
//			struct BlockElement* block = LIST_LAST(&freeBlockLists[class_index]);
//			if(block != NULL){
//			    LIST_REMOVE(&freeBlockLists[class_index], block);
//			    int pageNum = ((uint32)block - dynAllocStart) / PAGE_SIZE;
//			    pageBlockInfoArr[pageNum].num_of_free_blocks--;
//			    return (void*)block;
//			} else {
//			    // should not occur, but you can handle this edge case
//			    return NULL;
//			}
//
//		}
//	}
//	return NULL;

	//Comment the following line
	//panic("alloc_block() Not implemented yet");



	if (size == 0)
	    return NULL;

	uint32 sizePowOfTwo = 8;
	uint32 index = 0;

	if (size > 8) {
	    uint32 p = 1;
	    while (p < size)
	        p <<= 1;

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

			for(uint32 offset = 0; offset+sizePowOfTwo <= PAGE_SIZE; offset+=sizePowOfTwo){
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
		panic("fuck");






	//TODO: [PROJECT'25.BONUS#1] DYNAMIC ALLOCATOR - block if no free block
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

	uint32 sizePowOfTwo = pageBlockInfoArr[pageNum].block_size;
	uint32 index = 0;



	uint32 n = sizePowOfTwo;
	while (n > 8) {
	     n >>= 1;
	     index++;
	  }



	//can use get block size
	pageBlockInfoArr[pageNum].num_of_free_blocks++;
	if (pageBlockInfoArr[pageNum].num_of_free_blocks == (PAGE_SIZE /pageBlockInfoArr[pageNum].block_size)){
		pageBlockInfoArr[pageNum].num_of_free_blocks = 0;
		pageBlockInfoArr[pageNum].block_size = 0;
		LIST_INSERT_TAIL(&freePagesList, &pageBlockInfoArr[pageNum]);
		LIST_INIT(&freeBlockLists[index]);
		return_page(va);
	}
	else{
		LIST_INSERT_TAIL(&freeBlockLists[index], (struct BlockElement*)ROUNDDOWN(va,PAGE_SIZE));
	}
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
	//Comment the following line
	panic("realloc_block() Not implemented yet");
}
