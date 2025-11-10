#include "kheap.h"

#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include <kern/conc/sleeplock.h>
#include <kern/proc/user_environment.h>
#include <kern/mem/memory_manager.h>
#include "../conc/kspinlock.h"

//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
uint32 virtual_pageCount;
uint32 Virtual_Page_number[1<<20];
//==============================================
// [1] INITIALIZE KERNEL HEAP:
//==============================================


//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #0 kheap_init [GIVEN]
//Remember to initialize locks (if any)
void kheap_init() {
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		initialize_dynamic_allocator(KERNEL_HEAP_START,
		KERNEL_HEAP_START + DYN_ALLOC_MAX_SIZE);
		set_kheap_strategy(KHP_PLACE_CUSTOMFIT);
		kheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
		kheapPageAllocBreak = kheapPageAllocStart;
	}
	//==================================================================================
	//==================================================================================
}

//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va) {
	int ret = alloc_page(ptr_page_directory, ROUNDDOWN((uint32 )va, PAGE_SIZE),
	PERM_WRITEABLE, 1);
	if (ret < 0)
		panic("get_page() in kern: failed to allocate page from the kernel");
	return 0;
}

//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va) {
	unmap_frame(ptr_page_directory, ROUNDDOWN((uint32 )va, PAGE_SIZE));
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//
//===================================
// [1] ALLOCATE SPACE IN KERNEL HEAP:
//===================================
int myReserve714(uint32 va, uint32 numPage) {
	//struct FrameInfo *cur = NULL;
	//struct FrameInfo *prev = NULL;
	uint32 addr = va;
	int perm = PERM_PRESENT | PERM_WRITEABLE;
	uint32 intrenal_start = va;

	Virtual_Page_number[va>>12] = numPage;
	for (int i = 0; i < numPage; i++) {
		struct FrameInfo *cur = NULL;
		if (allocate_frame(&cur) != 0 || cur == NULL)
			return -1;
		cur->pageNumber = intrenal_start;

		if (map_frame(ptr_page_directory, cur, addr, perm) != 0) {
			free_frame(cur);
			return -1;
		}
		addr += PAGE_SIZE;

		/*

		 if (i == 0)
		 cur->pages = numPage;
		 else
		 cur->pages = 0;
		 cur->strat_page = intrenal_start;
		 cur->pageNumber = addr / PAGE_SIZE;
		 ;
		 cur->next_alloc = NULL;


		 if (map_frame(ptr_page_directory, cur, addr, perm) != 0) {
		 free_frame(cur);
		 return -1;
		 }


		 if (prev != NULL)
		 prev->next_alloc = cur;

		 prev = cur;
		 addr += PAGE_SIZE;
		 */
	}
	return 0;
}

void* kmalloc(unsigned int size) {
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #1 kmalloc
	//Your code is here
	if (kheapPageAllocBreak >= KERNEL_HEAP_MAX)
		panic("out of Kernel\n");
	if (get_kheap_strategy() != KHP_PLACE_CUSTOMFIT) {
		return NULL;
	}
	if (size == 0) {
		return NULL;
	}
	if (size <= DYN_ALLOC_MAX_BLOCK_SIZE) {
		return alloc_block(size);
	}

	uint32 myVA = kheapPageAllocStart;
	uint32 NumOFPAGE = ROUNDUP(size,PAGE_SIZE) / PAGE_SIZE;

	struct FrameInfo *myFrame = NULL;

	if (kheapPageAllocBreak == kheapPageAllocStart) {
		if (kheapPageAllocBreak == 0)
			panic("error\n");
		int isDone = myReserve714(myVA, NumOFPAGE);
		if (isDone != 0)
			return NULL;
		kheapPageAllocBreak += NumOFPAGE * (PAGE_SIZE);
		return (void*) myVA;
	} else {
		//exact fit

		int numFreeFrame = 0;
		uint32 *pTable = NULL;
		while (myVA < kheapPageAllocBreak) {
			myFrame = get_frame_info(ptr_page_directory, myVA, &pTable);
			if (myFrame == NULL) {
				numFreeFrame++;

			} else {
				numFreeFrame = 0;
			}
			myVA += PAGE_SIZE;
			if (numFreeFrame == NumOFPAGE) {
				//found
				uint32 startAlloc = myVA - (NumOFPAGE * PAGE_SIZE);
				int isDone = myReserve714(startAlloc, NumOFPAGE);
				if (isDone != 0)
					return NULL;
				return (void*) startAlloc;

			}
		}

		//worst fit

		myVA = kheapPageAllocStart;
		myFrame = NULL;
		numFreeFrame = 0;
		uint32 max_size = 0;
		uint32 maxStart = kheapPageAllocStart;
		while (myVA < kheapPageAllocBreak) {
			myFrame = get_frame_info(ptr_page_directory, myVA, &pTable);
			if (myFrame == NULL) {
				numFreeFrame++;
				if (max_size < numFreeFrame) {
					maxStart = myVA + (numFreeFrame - 1) * PAGE_SIZE;
				}

			} else {

				numFreeFrame = 0;
			}
			myVA += PAGE_SIZE;
		}

		if (numFreeFrame >= NumOFPAGE) {
			int isDone = myReserve714(maxStart, NumOFPAGE);
			if (isDone != 0)
				return NULL;
			return (void *)maxStart;
		}

		if (NumOFPAGE * PAGE_SIZE > KERNEL_HEAP_MAX - kheapPageAllocBreak)
			return NULL;
		//expand heap

		if (kheapPageAllocBreak == 0)
			panic("1");

		uint32 oldBreak = kheapPageAllocBreak;
		if (NumOFPAGE * PAGE_SIZE > KERNEL_HEAP_MAX - kheapPageAllocBreak)
			return NULL;

		if (oldBreak == 0)
			panic("first");

		if (myReserve714(oldBreak, NumOFPAGE) != 0)
			return NULL;
		if (kheapPageAllocBreak == 0)
			panic("2");

		if (oldBreak == 0)
			panic("s");

		kheapPageAllocBreak = oldBreak + NumOFPAGE * PAGE_SIZE;

		if (kheapPageAllocBreak == 0)
			panic("panic final");
		return (void*) oldBreak;

	}
	//Comment the following line
	//kpanic_into_prompt("kmalloc() is not implemented yet...!!");
	return NULL;
	//TODO: [PROJECT'25.BONUS#3] FAST PAGE ALLOCATOR
}

//=================================
// [2] FREE SPACE FROM KERNEL HEAP:
//=================================

void kfree(void* virtual_address) {
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #2 kfree
	//Your code is here

	if (get_kheap_strategy() != KHP_PLACE_CUSTOMFIT)
		return;
	if (virtual_address == NULL)
		return;

	uint32 va = (uint32) virtual_address;
	if (va >= KERNEL_HEAP_MAX)
		panic("out of kernel\n");
	if (va >= KERNEL_HEAP_START
			&& va < (KERNEL_HEAP_START + DYN_ALLOC_MAX_SIZE)) {
		free_block(virtual_address);
		return;
	}

	if (va >= kheapPageAllocStart && va < KERNEL_HEAP_MAX) {
		va = ROUNDDOWN(va, PAGE_SIZE);

		uint32 page_counter = Virtual_Page_number[va>>12] ;
		if (page_counter == 0)
			return;
		for(int i=0;i<page_counter;++i){

			return_page((void*)va);
			va +=PAGE_SIZE;
		}
		if(va==kheapPageAllocBreak){
			kheapPageAllocBreak -= PAGE_SIZE*page_counter;
		}


		return;
	}

	//Comment the following line
	//panic("kfree() is not implemented yet...!!");
}

//=================================
// [3] FIND VA OF GIVEN PA:
//=================================
unsigned int kheap_virtual_address(unsigned int physical_address) {
	struct FrameInfo * Fi = to_frame_info(physical_address);
	if (Fi == NULL || Fi->pageNumber == 0)
		return 0;
	uint32 of = physical_address & 0xFFF;
	uint32 v = Fi->pageNumber + of;
	return v;
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #3 kheap_virtual_address
	//Your code is here

	//Comment the following line
//	panic("kheap_virtual_address() is not implemented yet...!!");

	/*EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED */

}

//=================================
// [4] FIND PA OF GIVEN VA:
//=================================
unsigned int kheap_physical_address(unsigned int virtual_address) {

	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #4 kheap_physical_address
	//Your code is here
	uint32* pageTable = NULL;
	struct FrameInfo * Fi = get_frame_info(ptr_page_directory, virtual_address,
			&pageTable);
	if (Fi != NULL) {

		uint32 py = to_physical_address(Fi);
		uint32 of = virtual_address & 0xFFF;
		uint32 p = py + of;
		return p;
	}
	/*
	 get_page_table(ptr_page_directory, virtual_address, &pageTable);

	 if (pageTable != NULL) {
	 uint32 offset = PGOFF(virtual_address);
	 uint32 RamFrame = (pageTable[PTX(virtual_address)]);
	 uint32 pa = (RamFrame & 0xFFFFF000) | offset;

	 if (!(RamFrame & (~PERM_PRESENT)))
	 return 0;
	 return pa;
	 }
	 return 0;*/
	return 0;
	//Comment the following line
	//panic("kheap_physical_address() is not implemented yet...!!");

	/*EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED */
}

//=================================================================================//
//============================== BONUS FUNCTION ===================================//
//=================================================================================//
// krealloc():

//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to kmalloc().
//	A call with new_size = zero is equivalent to kfree().

extern __inline__ uint32 get_block_size(void *va);

void *krealloc(void *virtual_address, uint32 new_size) {
	//TODO: [PROJECT'25.BONUS#2] KERNEL REALLOC - krealloc
	//Your code is here
	//Comment the following line
	//panic("krealloc() is not implemented yet...!!");
	return NULL;
}
