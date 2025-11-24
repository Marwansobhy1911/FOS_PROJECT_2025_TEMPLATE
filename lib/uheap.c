#include <inc/lib.h>




//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
#define numofheap 122879
#define munses 0x82001000
static uint32 shared[numofheap];
//==============================================
// [1] INITIALIZE USER HEAP:
//==============================================
int __firstTimeFlag = 1;
static uint32 uheap_initial_start = 0;
void uheap_init()
{
	if(__firstTimeFlag)
	{
		initialize_dynamic_allocator(USER_HEAP_START, USER_HEAP_START + DYN_ALLOC_MAX_SIZE);
		uheapPlaceStrategy = sys_get_uheap_strategy();
		uheapPageAllocStart = dynAllocEnd + PAGE_SIZE;
		uheapPageAllocBreak = uheapPageAllocStart;
		LIST_INIT(&freeSpaces);
		LIST_INIT(&takenSpaces);
//		freeSpaceHead = (struct freeSpace*) uheapPageAllocBreak;
//		get_page(freeSpaceHead);
//	    freeSpaceHead->size = 0;
//		LIST_INSERT_HEAD(&freeSpaces, freeSpaceHead);
		__firstTimeFlag = 0;


	}
}

//==============================================
// [2] GET A PAGE FROM THE KERNEL FOR DA:
//==============================================
int get_page(void* va)
{
	int ret = __sys_allocate_page(ROUNDDOWN(va, PAGE_SIZE), PERM_USER|PERM_WRITEABLE|PERM_UHPAGE);
	if (ret < 0)
		panic("get_page() in user: failed to allocate page from the kernel");
	return 0;
}

//==============================================
// [3] RETURN A PAGE FROM THE DA TO KERNEL:
//==============================================
void return_page(void* va)
{
	int ret = __sys_unmap_frame(ROUNDDOWN((uint32)va, PAGE_SIZE));
	if (ret < 0)
		panic("return_page() in user: failed to return a page to the kernel");
}

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=================================
// [1] ALLOCATE SPACE IN USER HEAP:
//=================================
void* malloc(uint32 size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'25.IM#2] USER HEAP - #1 malloc
	//Your code is here

	if(size <= DYN_ALLOC_MAX_BLOCK_SIZE){
		return alloc_block(size);
	}

	uint32 sizeNeeded = ROUNDUP(size, PAGE_SIZE);

	if(LIST_SIZE(&freeSpaces) != 0){

		struct freeSpace *iterableSpace;
		struct freeSpace *worstSpace = NULL;


		LIST_FOREACH_SAFE(iterableSpace, &freeSpaces, freeSpace){
			if(iterableSpace->size == sizeNeeded){
				struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
				newTakenSpace->va = iterableSpace->va;
				newTakenSpace->size = iterableSpace->size;
				LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);

				LIST_REMOVE(&freeSpaces, iterableSpace);
				sys_allocate_user_mem(iterableSpace->va, iterableSpace->size);
				return (void*) iterableSpace->va;
			}
			else if(iterableSpace->size > sizeNeeded){
				if(worstSpace == NULL || worstSpace->size < iterableSpace->size){
					worstSpace = iterableSpace;
				}

			}
		}

		if(worstSpace != NULL){
			struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
			newTakenSpace->va = worstSpace->va;
			newTakenSpace->size = sizeNeeded;

			LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);

			LIST_REMOVE(&freeSpaces, worstSpace);
			sys_allocate_user_mem(worstSpace->va, sizeNeeded);


			struct freeSpace *leftOverSpace = malloc(sizeof(struct freeSpace));
			leftOverSpace->va = worstSpace->va + sizeNeeded;
			leftOverSpace->size = worstSpace->size - sizeNeeded;
			LIST_INSERT_TAIL(&freeSpaces, leftOverSpace);

			uint32 allocVa = worstSpace->va;
			free(worstSpace);

			return (void*) allocVa;
		}


	}
	uint32 newBreak = uheapPageAllocBreak + sizeNeeded;
	if(uheapPageAllocBreak > USER_HEAP_MAX  - sizeNeeded ){
		return NULL;
	}

	uint32 freeSpaceVa = uheapPageAllocBreak;

	struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
	newTakenSpace->va = freeSpaceVa;
	newTakenSpace->size = sizeNeeded;
	LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);

	uheapPageAllocBreak = newBreak;

	sys_allocate_user_mem(freeSpaceVa, sizeNeeded);

	return (void*) freeSpaceVa;
	//Comment the following line


	//panic("malloc() is not implemented yet...!!");

}

//=================================
// [2] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{
//	//TODO: [PROJECT'25.IM#2] USER HEAP - #3 free
//	//Your code is here
	if(virtual_address == NULL){
		return;
	}

	uint32 va = (uint32) virtual_address;
	if(va >= dynAllocStart && va <= dynAllocEnd){
		free_block(virtual_address);
		return;
	}
	else if(va >= uheapPageAllocStart && va <= uheapPageAllocBreak){




		struct freeSpace *iterableFree;
		LIST_FOREACH_SAFE(iterableFree, &takenSpaces, freeSpace){
			if(iterableFree->va == va){


				LIST_REMOVE(&takenSpaces, iterableFree);

				struct freeSpace *newFreeSpace = malloc(sizeof(struct freeSpace));
				newFreeSpace->va = va;
				newFreeSpace->size = iterableFree->size;

				LIST_INSERT_TAIL(&freeSpaces, newFreeSpace);
				sys_free_user_mem(ROUNDDOWN(va, PAGE_SIZE), iterableFree->size);

				free(iterableFree);

				struct freeSpace *iterableMerge;
				LIST_FOREACH_SAFE(iterableMerge, &freeSpaces, freeSpace){
                    if(iterableMerge == newFreeSpace){
                    	continue;
                    }
					if(iterableMerge->va + iterableMerge->size == newFreeSpace->va){
						iterableMerge->size += newFreeSpace->size;
						LIST_REMOVE(&freeSpaces, newFreeSpace);
						free(newFreeSpace);
						newFreeSpace = iterableMerge;

					}
					if(newFreeSpace->va + newFreeSpace->size == iterableMerge->va){
					    newFreeSpace->size += iterableMerge->size;
					    LIST_REMOVE(&freeSpaces, iterableMerge);
					    free(iterableMerge);
					}
				}
				if(ROUNDUP(newFreeSpace->va + newFreeSpace->size, PAGE_SIZE) == uheapPageAllocBreak){

					uheapPageAllocBreak = ROUNDDOWN(newFreeSpace->va, PAGE_SIZE);
				}


				return;

			}

		}
		panic("don't know");


	}
	else{
		panic("INVALID ADDRESS");
	}


	//Comment the following line

	//panic("free() is not implemented yet...!!");

}

//=================================
// helper fun
//=================================
void dump_free_taken(void)
{
    struct freeSpace *it;

    cprintf("[DUMP] FREE SPACES:\n");
    LIST_FOREACH(it, &freeSpaces) {
        cprintf("   FREE:  va=%x size=%u\n", it->va, it->size);
    }

    cprintf("[DUMP] TAKEN SPACES:\n");
    LIST_FOREACH(it, &takenSpaces) {
        cprintf("   TAKEN: va=%x size=%u\n", it->va, it->size);
    }
}
//=================================
// [3] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #2 smalloc
	//Your code is here
	//Comment the following line
	//panic("smalloc() is not implemented yet...!!");

	 if (uheap_initial_start == 0) uheap_initial_start = uheapPageAllocStart;

		    cprintf("\n[SHARED] smalloc(name='%s', size=%u, writable=%u)\n",
		            sharedVarName?sharedVarName:"(null)", size, isWritable);

		    uint32 needed = ROUNDUP(size, PAGE_SIZE);
		    cprintf("[SHARED] needed(bytes) = %u\n", needed);
		    if (needed == 0 || needed > USER_HEAP_MAX) return NULL;

		    struct freeSpace *iter, *exact = NULL, *worst = NULL;

		    /* search free list */
		    LIST_FOREACH(iter, &freeSpaces) {
		        cprintf("[SHARED] scan FREE: va=%x size=%u\n", iter->va, iter->size);
		        if (iter->size == needed) { exact = iter; break; }
		        if (iter->size > needed) {
		            if (worst == NULL || iter->size > worst->size) worst = iter;
		        }
		    }

		    /* EXACT */
		    if (exact != NULL) {
		        cprintf("[SHARED] EXACT candidate va=%x size=%u\n", exact->va, exact->size);
		        if (exact->va < uheap_initial_start || exact->va + needed > USER_HEAP_MAX) {
		            cprintf("[SHARED] exact out of bounds -> reject\n"); return NULL;
		        }

		        cprintf("[SHARED] calling sys_create_shared_object at va=%x size=%u\n", exact->va, needed);
		        int r = sys_create_shared_object(sharedVarName, needed, isWritable, (void*)exact->va);
		        cprintf("[SHARED] sys_create returned %d\n", r);
		        if (r < 0) return NULL;
		    uint32 indx=(exact->va-munses)>>12;
		      shared[indx]=r;

		     //   arrva[exact->va>>12]=r;
		        /* move node from free -> taken (reuse node) */
		        LIST_REMOVE(&freeSpaces, exact);
		        exact->size = needed;
		        LIST_INSERT_TAIL(&takenSpaces, exact);

		        dump_free_taken();
		        return (void*) exact->va;
		    }

		    /* WORST */
		    if (worst != NULL) {
		        uint32 allocVA = worst->va;
		        uint32 oldSize = worst->size;

		        if (allocVA < uheap_initial_start || allocVA + needed > USER_HEAP_MAX) {
		            cprintf("[SHARED] worst out of bounds -> reject\n"); return NULL;
		        }

		        cprintf("[SHARED] calling sys_create_shared_object at va=%x size=%u\n", allocVA, needed);
		        int r = sys_create_shared_object(sharedVarName, needed, isWritable, (void*)allocVA);
		        cprintf("[SHARED] sys_create returned %d\n", r);
		        if (r < 0) return NULL;

		        /* remove worst from free -> set as taken node */
		        LIST_REMOVE(&freeSpaces, worst);
		        worst->size = needed;
		        LIST_INSERT_TAIL(&takenSpaces, worst);

		        /* leftover */
		        if (oldSize > needed) {
		            struct freeSpace *left = malloc(sizeof(struct freeSpace));
		            if (left) {
		                left->va = allocVA + needed;
		                left->size = oldSize - needed;
		                LIST_INSERT_TAIL(&freeSpaces, left);
		                cprintf("[SHARED] leftover created va=%x size=%u\n", left->va, left->size);
		            } else {
		                cprintf("[SHARED] WARNING: leftover metadata alloc failed\n");
		            }
		        }

		        dump_free_taken();
		        return (void*) allocVA;
		    }

		    /* EXTEND */
		    if (uheapPageAllocBreak > USER_HEAP_MAX - needed) {
		        cprintf("[SHARED] extend would overflow -> reject\n"); return NULL;
		    }

		    uint32 allocVA = uheapPageAllocBreak;
		    uint32 newBreak = allocVA + needed;
		    if (newBreak > USER_HEAP_MAX) { cprintf("[SHARED] newBreak > USER_HEAP_MAX\n"); return NULL; }

		    cprintf("[SHARED] calling sys_create_shared_object at break va=%x size=%u\n", allocVA, needed);
		    int r = sys_create_shared_object(sharedVarName, needed, isWritable, (void*)allocVA);
		    cprintf("[SHARED] sys_create returned %d\n", r);
		    if (r < 0) return NULL;

		    /* advance break and record taken node */
		    uheapPageAllocBreak = newBreak;
		    struct freeSpace *node = malloc(sizeof(struct freeSpace));
		    if (!node) {
		        cprintf("[SHARED] metadata alloc failed -> rollback pages\n");
		        sys_free_user_mem(allocVA, needed);
		        uheapPageAllocBreak = allocVA;
		        return NULL;
		    }
		    node->va = allocVA; node->size = needed;
		    LIST_INSERT_TAIL(&takenSpaces, node);

		    dump_free_taken();
		    return (void*) allocVA;

}

//========================================
// [4] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #4 sget
	//Your code is here
	//Comment the following line
	//panic("sget() is not implemented yet...!!");
	if (sharedVarName == NULL || ownerEnvID < 0)
		   return NULL;

		    cprintf("\n[SHARED] sget(owner=%d, name='%s')\n",
		            ownerEnvID, sharedVarName);

		    if (uheap_initial_start == 0)
		        uheap_initial_start = uheapPageAllocStart;


		    int objSize = sys_size_of_shared_object(ownerEnvID, sharedVarName);
		    cprintf("[SHARED] kernel returned objSize=%d\n", objSize);

		    if (objSize < 0)
		        return NULL;

		    uint32 needed = ROUNDUP((uint32)objSize, PAGE_SIZE);
		    if (needed == 0 || needed > USER_HEAP_MAX)
		        return NULL;

		    struct freeSpace *iter, *exact = NULL, *worst = NULL;


		    LIST_FOREACH(iter, &freeSpaces) {
		        cprintf("[SHARED] free block: va=%x size=%u\n", iter->va, iter->size);

		        if (iter->size == needed) {
		            exact = iter;
		            break;
		        }

		        if (iter->size > needed) {
		            if (worst == NULL || iter->size > worst->size)
		                worst = iter;
		        }
		    }


		    if (exact != NULL) {
		        uint32 allocVA = exact->va;
		        cprintf("[SHARED] exact-fit at va=%x\n", allocVA);

		        int r = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)allocVA);
		        cprintf("[SHARED] sys_get_shared_object returned %d\n", r);
		        if (r < 0) return NULL;

		        LIST_REMOVE(&freeSpaces, exact);
		        exact->size = needed;
		        LIST_INSERT_TAIL(&takenSpaces, exact);

		        dump_free_taken();
		        return (void*)allocVA;
		    }


		    if (worst != NULL) {
		        uint32 allocVA = worst->va;
		        uint32 oldSize = worst->size;

		        cprintf("[SHARED] worst-fit at va=%x oldSize=%u\n", allocVA, oldSize);

		        int r = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)allocVA);
		        cprintf("[SHARED] sys_get_shared_object returned %d\n", r);
		        if (r < 0) return NULL;

		        LIST_REMOVE(&freeSpaces, worst);
		        worst->size = needed;
		        LIST_INSERT_TAIL(&takenSpaces, worst);


		        if (oldSize > needed) {
		            struct freeSpace *left = malloc(sizeof(struct freeSpace));
		            if (left) {
		                left->va   = allocVA + needed;
		                left->size = oldSize - needed;
		                LIST_INSERT_TAIL(&freeSpaces, left);
		                cprintf("[SHARED] leftover created: va=%x size=%u\n",
		                        left->va, left->size);
		            }
		        }

		        dump_free_taken();
		        return (void*)allocVA;
		    }


		    // EXTEND
		    if (uheapPageAllocBreak > USER_HEAP_MAX - needed) {
		        cprintf("[SHARED] extend would exceed heap\n");
		        return NULL;
		    }

		    uint32 allocVA = uheapPageAllocBreak;
		    uint32 newBreak = allocVA + needed;

		    cprintf("[SHARED] extend: allocVA=%x -> newBreak=%x\n",
		            allocVA, newBreak);

		    int r = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)allocVA);
		    cprintf("[SHARED] sys_get_shared_object returned %d\n", r);
		    if (r < 0)
		        return NULL;


		    uheapPageAllocBreak = newBreak;

		    struct freeSpace *node = malloc(sizeof(struct freeSpace));
		    if (!node) {
		        cprintf("[SHARED] metadata alloc failed -> rollback mapping\n");
		        sys_free_user_mem(allocVA, needed);
		        uheapPageAllocBreak = allocVA;
		        return NULL;
		    }

		    node->va   = allocVA;
		    node->size = needed;
		    LIST_INSERT_TAIL(&takenSpaces, node);

		    dump_free_taken();
		    return (void*)allocVA;


}


//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//


//=================================
// REALLOC USER SPACE:
//=================================
//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to malloc().
//	A call with new_size = zero is equivalent to free().

//  Hint: you may need to use the sys_move_user_mem(...)
//		which switches to the kernel mode, calls move_user_mem(...)
//		in "kern/mem/chunk_operations.c", then switch back to the user mode here
//	the move_user_mem() function is empty, make sure to implement it.
void *realloc(void *virtual_address, uint32 new_size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================
	panic("realloc() is not implemented yet...!!");
}


//=================================
// FREE SHARED VARIABLE:
//=================================
//	This function frees the shared variable at the given virtual_address
//	To do this, we need to switch to the kernel, free the pages AND "EMPTY" PAGE TABLES
//	from main memory then switch back to the user again.
//
//	use sys_delete_shared_object(...); which switches to the kernel mode,
//	calls delete_shared_object(...) in "shared_memory_manager.c", then switch back to the user mode here
//	the delete_shared_object() function is empty, make sure to implement it.
void sfree(void* virtual_address)
{
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - sfree
	//Your code is here
	//Comment the following line
	panic("sfree() is not implemented yet...!!");

	//	1) you should find the ID of the shared variable at the given address
	//	2) you need to call sys_freeSharedObject()

	if (virtual_address==NULL)
		return;
	if ((uint32)virtual_address < munses || (uint32)virtual_address>= USER_HEAP_MAX)
		panic("NOT shared");
	if ((uint32)virtual_address%PAGE_SIZE!=0)
		panic("VA not start");
	uint32 index=((uint32)virtual_address-munses)>>12;
	int id=shared[index];
	if (id==0) panic("NO shared");
	shared[index]=0;
	sys_delete_shared_object(id,virtual_address);
}


//==================================================================================//
//========================== MODIFICATION FUNCTIONS ================================//
//==================================================================================//
