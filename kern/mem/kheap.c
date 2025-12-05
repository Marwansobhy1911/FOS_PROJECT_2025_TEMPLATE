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

uint32 Virtual_Page_number[1 << 20];
uint32 pa_to_va_map[1 << 20];
uint32 our_free_page_space;
struct kspinlock kernel_lock;

//uint32 acquire_count;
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
		our_free_page_space = KERNEL_HEAP_MAX -kheapPageAllocStart;
	}
	//==================================================================================
	//==================================================================================
	init_kspinlock(&kernel_lock, "Kerenl Lock");
}

void _alloc_frame(void* va){
	uint32 * ptr = NULL;
	struct FrameInfo * ff = get_frame_info(ptr_page_directory,
					ROUNDDOWN((uint32 )va, PAGE_SIZE), &ptr);
	pa_to_va_map[to_physical_address(ff)>>12]=ROUNDDOWN((uint32 )va, PAGE_SIZE);
}
void _remove_frame(void* va){
	uint32 * ptr = NULL;
		struct FrameInfo * ff = get_frame_info(ptr_page_directory,
				ROUNDDOWN((uint32 )va, PAGE_SIZE), &ptr);
		pa_to_va_map[to_physical_address(ff)>>12]=-1;
}
//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va) {
	int ret = alloc_page(ptr_page_directory, ROUNDDOWN((uint32 )va, PAGE_SIZE),
	PERM_WRITEABLE, 1);
	uint32 * ptr = NULL;
	struct FrameInfo* tst = get_frame_info(ptr_page_directory,ROUNDDOWN((uint32 )va,PAGE_SIZE), &ptr);
	tst->page_number = ROUNDDOWN((uint32 )va,PAGE_SIZE);
	_alloc_frame(va);
	if (ret < 0)
		panic("get_page() in kern: failed to allocate page from the kernel");
	return 0;
}

//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va) {
	uint32 * ptr = NULL;
	//cprintf("{4.1}");
	struct FrameInfo * ff = get_frame_info(ptr_page_directory,ROUNDDOWN((uint32 )va, PAGE_SIZE), &ptr);
	//cprintf("{4.2}");
	_remove_frame(va);
	//cprintf("{4.3}");
	if(ff==NULL)
		panic("kosom el pagenumber");
	if(ff!=NULL)
		ff->page_number = 0;
	//int fff=ff->references;
	//cprintf("{4.4}");
	unmap_frame(ptr_page_directory, ROUNDDOWN((uint32 )va, PAGE_SIZE));
	//cprintf("{4.5}");
	/*if(ff->references==0)
		free_frame(ff); at un-map frame (decrement reference)*/
	//int fffff =ff->references;
	//cprintf("%d---%d\n",fff,fffff);

}


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//
//===================================
// [1] ALLOCATE SPACE IN KERNEL HEAP:
//===================================
int myReserve714(const uint32 va, uint32 numPage) {
	uint32 addr = va;
	int perm = PERM_PRESENT | PERM_WRITEABLE;


	Virtual_Page_number[va >> 12] = numPage;
	struct FrameInfo * prev=NULL;
	for (int i = 0; i < numPage; i++) {
		Virtual_Page_number[va >> 12] = numPage;
		struct FrameInfo *cur = NULL;
		if (allocate_frame(&cur) != 0 || cur == NULL)
			return -1;
		cur->page_number = addr;
		cur->start_proc =va;

		if (map_frame(ptr_page_directory, cur, addr, perm) != 0) {
			//free_frame(cur);  handled at map_frame
			return -1;
		}
		pa_to_va_map[to_physical_address(cur)>>12]=addr;
		addr += PAGE_SIZE;
		if(prev!=NULL){
			prev->prev_next_info.le_next = cur;
		}
		prev =cur;
	}
	prev->prev_next_info.le_next=NULL;
	our_free_page_space-=  PAGE_SIZE *numPage;
	return 0;
}

void* kmalloc(unsigned int size) {
	//TODO: [PROJECT'25.GM#2] KERNEL HEAP - #1 kmalloc
	//Your code is here
	if (!holding_kspinlock(&kernel_lock))
		acquire_kspinlock(&kernel_lock);

	if (kheapPageAllocBreak >= KERNEL_HEAP_MAX)
		panic("out of Kernel\n");
	if ((get_kheap_strategy() != KHP_PLACE_CUSTOMFIT) || (size == 0)) {
		return NULL;
	}
	if(our_free_page_space<ROUNDUP(size, PAGE_SIZE) ){
		return NULL;
	}

	if (size <= DYN_ALLOC_MAX_BLOCK_SIZE) {
		void * ret =alloc_block(size);
		if (holding_kspinlock(&kernel_lock))
					release_kspinlock(&kernel_lock);
		return ret;
	}

	uint32 myVA = kheapPageAllocStart;
	uint32 NumOFPAGE = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	uint32 start_proc= kheapPageAllocStart;
	struct FrameInfo *myFrame = NULL;

	if (kheapPageAllocBreak == kheapPageAllocStart) {

		kheapPageAllocBreak += NumOFPAGE * PAGE_SIZE;
		if (myReserve714(start_proc, NumOFPAGE) != 0){
				if (holding_kspinlock(&kernel_lock))
					release_kspinlock(&kernel_lock);
					return NULL;
			}

			if (holding_kspinlock(&kernel_lock))
				release_kspinlock(&kernel_lock);
			return (void*) start_proc;
	} else {
		uint32 max_size = 0;
		uint32 maxStart = kheapPageAllocStart;
		// exact fit
		int numFreeFrame = 0;
		uint32 *pTable = NULL;
		myVA = kheapPageAllocStart;
		uint32 startAlloc = 0;
		int IsExact = 0;	//0-> false
		while (myVA < kheapPageAllocBreak) {
			myFrame = get_frame_info(ptr_page_directory, myVA, &pTable);
			if (myFrame == NULL) {
				numFreeFrame++;
				if ((uint32) numFreeFrame > max_size) {
					max_size = numFreeFrame;
					maxStart = myVA - (numFreeFrame - 1) * PAGE_SIZE;
				}
			} else {
				numFreeFrame = 0;
				//skip process
				uint32  tt =myFrame->start_proc;
				myVA =tt+ (Virtual_Page_number[tt>>12]*PAGE_SIZE);
				continue;
			}

			myVA += PAGE_SIZE;
			if ((uint32) numFreeFrame == NumOFPAGE) {
				// exact fit
				myFrame = get_frame_info(ptr_page_directory, myVA, &pTable);
				IsExact = 1;
				startAlloc = myVA - ((NumOFPAGE) * PAGE_SIZE);
				if (myFrame != NULL)
					break;
			} else {
				IsExact = 0;
				startAlloc = 0;
			}

		}
		if (IsExact == 1) {
			//uint32 startAlloc = myVA - ((NumOFPAGE) * PAGE_SIZE);
			start_proc=startAlloc;
			if (myReserve714(start_proc, NumOFPAGE) != 0){
					if (holding_kspinlock(&kernel_lock))
						release_kspinlock(&kernel_lock);
						return NULL;
				}

				if (holding_kspinlock(&kernel_lock))
					release_kspinlock(&kernel_lock);
				return (void*) start_proc;

		}else if (max_size >= NumOFPAGE) {
			start_proc =maxStart;
			if (myReserve714(start_proc, NumOFPAGE) != 0){
					if (holding_kspinlock(&kernel_lock))
						release_kspinlock(&kernel_lock);
						return NULL;
				}

				if (holding_kspinlock(&kernel_lock))
					release_kspinlock(&kernel_lock);
				return (void*) start_proc;

		}

		// expand heap
		if (NumOFPAGE * PAGE_SIZE > KERNEL_HEAP_MAX - kheapPageAllocBreak)
			return NULL;
		//uint32 oldBreak = kheapPageAllocBreak;
		start_proc =kheapPageAllocBreak;
		kheapPageAllocBreak = start_proc + NumOFPAGE * PAGE_SIZE;
		if (myReserve714(start_proc, NumOFPAGE) != 0){
				if (holding_kspinlock(&kernel_lock))
					release_kspinlock(&kernel_lock);
					return NULL;
			}
		if (holding_kspinlock(&kernel_lock))
			release_kspinlock(&kernel_lock);
		return (void*) start_proc;

	}
	return NULL;
	//Comment the following line
	//kpanic_into_prompt("kmalloc() is not implemented yet...!!");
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

	if (!holding_kspinlock(&kernel_lock))
			acquire_kspinlock(&kernel_lock);

	if (va >= KERNEL_HEAP_START
			&& va < (KERNEL_HEAP_START + DYN_ALLOC_MAX_SIZE)) {
		free_block(virtual_address);
		if (holding_kspinlock(&kernel_lock))
				release_kspinlock(&kernel_lock);
		return;
	}

	if (va >= kheapPageAllocStart && va < KERNEL_HEAP_MAX) {
			va = ROUNDDOWN(va, PAGE_SIZE);
		uint32 *ptr=NULL;
		struct FrameInfo * del=get_frame_info(ptr_page_directory,va,&ptr);
		if(va !=del->start_proc){
			ptr=NULL;
			va =del->start_proc ;
			del=get_frame_info(ptr_page_directory,va,&ptr);
		}
		uint32 page_counter = Virtual_Page_number[va >> 12];
		if (page_counter == 0)	return;
		Virtual_Page_number[va >> 12] = 0;
		while(del!=NULL){
			struct FrameInfo * nxt=del->prev_next_info.le_next;
			del->prev_next_info.le_next=NULL;
			pa_to_va_map[to_physical_address(del)>>12]=-1;
			del->start_proc=0;
			return_page((void*) del->page_number);
			//page_counter++;
			del = nxt;
		}
		/*for (int i = 0; i < page_counter; ++i) {
			Virtual_Page_number[va >> 12] = 0;
			return_page((void*) va);
			va += PAGE_SIZE;
		}*/
		va += PAGE_SIZE*page_counter;
		if (va == kheapPageAllocBreak)
			kheapPageAllocBreak -= (page_counter * PAGE_SIZE);
		while (kheapPageAllocBreak > kheapPageAllocStart) {
			uint32 lastVA = kheapPageAllocBreak - PAGE_SIZE;
			uint32 *pt = NULL;
			struct FrameInfo *lastF = get_frame_info(ptr_page_directory, lastVA,
					&pt);
			if (lastF != NULL)
				break;
			kheapPageAllocBreak -= PAGE_SIZE;
		}
		our_free_page_space +=  PAGE_SIZE *page_counter;

		/*while(kheapPageAllocBreak>kheapPageAllocStart){
		 uint32 lastVA= kheapPageAllocBreak-PAGE_SIZE;
		 uint32 * ll=NULL;
		 struct FrameInfo * ff= get_frame_info(ptr_page_directory, lastVA, &ll);
		 if(ll!=NULL)
		 break;
		 kheapPageAllocBreak -=PAGE_SIZE;
		 }
		 */
		if (!holding_kspinlock(&kernel_lock))
				release_kspinlock(&kernel_lock);
		return;
	}

	//Comment the following line
	//panic("kfree() is not implemented yet...!!");
}

//=================================
// [3] FIND VA OF GIVEN PA:
//=================================
unsigned int kheap_virtual_address(unsigned int physical_address) {
	char *zero="0";
	int zeroz=strtol(zero,NULL,10);
	struct FrameInfo * meshvirtualadd = to_frame_info(physical_address);
	if (meshvirtualadd == NULL || meshvirtualadd->page_number == 0)
		return zeroz;
	uint32 frame =physical_address>>12;
	if(pa_to_va_map[frame]!=meshvirtualadd->page_number)
		return 0;
	uint32 eloffest1911 = physical_address & 0xFFF;
	return meshvirtualadd->page_number|eloffest1911;
	uint32 mmmmmmmmmmmm = (meshvirtualadd->page_number<<12) + eloffest1911;
	return mmmmmmmmmmmm;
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
	char *zero1="0";
	int zeroz2=strtol(zero1,NULL,10);
	uint32* pageTable = NULL;
	struct FrameInfo * Marwanframe = get_frame_info(ptr_page_directory, virtual_address,
			&pageTable);
	if (Marwanframe != NULL) {

		uint32 marwanphysical = to_physical_address(Marwanframe);
		uint32 marwanoffest = virtual_address & 0xFFF;
		uint32 Marwanphy = marwanphysical + marwanoffest;
		return Marwanphy;
	}
	return zeroz2;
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
	//panic("");
	uint32 va = (uint32)virtual_address;

	if (va >= KERNEL_HEAP_MAX)
		panic("out of kernel\n");
	if (get_kheap_strategy() != KHP_PLACE_CUSTOMFIT)
		return NULL;
	if (virtual_address == NULL)
		return kmalloc(new_size);
	if (new_size == 0) {
		kfree(virtual_address);
		return NULL;
	}

	if (!holding_kspinlock(&kernel_lock))
		acquire_kspinlock(&kernel_lock);
	uint32 old_va = (uint32) virtual_address;
	uint32 oldPages = Virtual_Page_number[old_va >> 12];
	if (oldPages == 0)
		return NULL;

	uint32 oldSize = oldPages * PAGE_SIZE;
	uint32 newPages = ROUNDUP(new_size, PAGE_SIZE) / PAGE_SIZE;
	uint32 diff ;
	int diffpage;
	int bigger =0;
	if (newPages == oldPages)
		return virtual_address;
	if(oldSize>new_size){
		diff =oldSize-new_size;
		diffpage =oldPages-newPages;
	}else{
		diff =new_size-oldSize;
		diffpage =newPages-oldPages;
		bigger=1;
	}
	uint32 first_after_old = old_va + oldPages * PAGE_SIZE;
	uint32 *pt = NULL;
	if(bigger){//==1
		int isenough=1;
		uint32 cc =first_after_old;
		for(int i=0;i<diffpage;i++){
			struct FrameInfo * ff =get_frame_info(ptr_page_directory,cc,&pt);
			if(ff!=NULL){
				isenough=0;
				break;
			}
			cc+=PAGE_SIZE;
		}
		if(isenough){
			if(myReserve714(first_after_old,diffpage)!=0){
				if (holding_kspinlock(&kernel_lock))
					release_kspinlock(&kernel_lock);
				return NULL;
			}
			first_after_old-=PAGE_SIZE;
			struct FrameInfo * after =get_frame_info(ptr_page_directory,first_after_old,&pt);
			struct FrameInfo * before=get_frame_info(ptr_page_directory,first_after_old,&pt);
			before->prev_next_info.le_next =after;
			our_free_page_space -=diff;
			Virtual_Page_number[va>>12]=newPages;
			if (holding_kspinlock(&kernel_lock))
				release_kspinlock(&kernel_lock);
			return virtual_address;
		}
		void * newVA =kmalloc(new_size);
		uint32 vaaa = (uint32)newVA;
		memmove(newVA,virtual_address,oldSize);
		Virtual_Page_number[vaaa>>12]=newPages;
		kfree(virtual_address);
		if (holding_kspinlock(&kernel_lock))
			release_kspinlock(&kernel_lock);
		return newVA;
	}else{
		uint32 dd  =old_va +newPages*PAGE_SIZE;
		struct FrameInfo * del=get_frame_info(ptr_page_directory,dd,&pt);
		cprintf("\nin\n\n");
		while(del!=NULL){
			//cprintf("{1}");
			struct FrameInfo * nt = del->prev_next_info.le_next;
			//cprintf("{2}");
			//cprintf("{3}");
			del->start_proc = 0;
			//cprintf("{4}");
		//	if(del==NULL)
			//	panic("6666");

		//	if(pa_to_va_map[to_physical_address(del)>>12]==0)
		//		panic("tt");
			return_page((void*) pa_to_va_map[to_physical_address(del)>>12]);
//			return_page((void*)del->page_number);
			pa_to_va_map[to_physical_address(del) >> 12] = -1;
			//cprintf("{5}\n");
			if(nt)
				del = nt;
			else
				break;
		}
		cprintf("\nout\n\n");
		uint32 vaaa = (uint32)virtual_address;
		Virtual_Page_number[vaaa>>12]=newPages;
		our_free_page_space +=diff;
		if (holding_kspinlock(&kernel_lock))
			release_kspinlock(&kernel_lock);
		return virtual_address;
	}
//return NULL;
	//Comment the following line
	//panic("krealloc() is not implemented yet...!!");

}
