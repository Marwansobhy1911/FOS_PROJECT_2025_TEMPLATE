#include <inc/lib.h>






//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//==============================================
// [1] INITIALIZE USER HEAP:
//==============================================
int __firstTimeFlag = 1;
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
//#if USE_KEHEAP
//
//	cprintf("DEBUG: malloc called with size = %d\n", size);
//	uint32 numOfPagesNeeded = ROUNDUP(size, PAGE_SIZE) /PAGE_SIZE;
//	uint32 sizeNeeded = numOfPagesNeeded*PAGE_SIZE;
//
//	cprintf("DEBUG: After ROUNDUP - numOfPagesNeeded = %d, sizeNeeded = %d\n",
//	            numOfPagesNeeded, sizeNeeded);
//
//
//
//	if(size <= DYN_ALLOC_MAX_BLOCK_SIZE){
//		cprintf("CASE 1: Block allocator\n");
//		return alloc_block(size);
//	}
//
////	else{
////		if(freeSpaceCounter != 0){
////			struct freeSpace *tempSpace;
////			struct freeSpace *tempLargerSpace = NULL;
////
////			LIST_FOREACH(tempSpace, &freeSpaces){
////				if(tempSpace->size == sizeNeeded){
////					LIST_REMOVE(&freeSpaces, tempSpace);
////					freeSpaceCounter--;
////
//////					allocate_user_mem(myEnv, tempSpace->currVa, tempSpace->size);
////
////
////					uint32 currVa = tempSpace->currVa;
////					for(uint32 offset = 0; offset < tempSpace->size; offset+=PAGE_SIZE){
////						get_page((void*)(currVa + offset));
////					}
////					return (void*) currVa;
////
////
////				}
////				if(tempSpace->size > sizeNeeded){
////						tempLargerSpace = tempSpace;
////					}
////
////			}
////			if(tempLargerSpace !=NULL){
//////				allocate_user_mem(myEnv, tempLargerSpace->currVa, tempLargerSpace->size);
////
////				uint32 currVa = tempLargerSpace->currVa;
////				for(uint32 offset = 0; offset < tempLargerSpace->size; offset+=PAGE_SIZE){
////					get_page((void*)(currVa + offset));
////				}
////				return (void*) currVa;
////			}
////			else{
////				//make new free space with requested size and add it to list
////				struct freeSpace *newFreeSpace;
////				newFreeSpace->currVa = uheapPageAllocBreak;
////				newFreeSpace->size = sizeNeeded;
////				LIST_INSERT_TAIL(&freeSpaces, newFreeSpace);
////				freeSpaceCounter++;
////
////				//update head
////				uint32 newBreak = uheapPageAllocBreak+sizeNeeded;
////				if(newBreak > USER_HEAP_MAX){
////					return NULL;
////				}
////				uheapPageAllocBreak = newBreak;
////				freeSpaceHead.currVa = uheapPageAllocBreak;
////
////
//////				allocate_user_mem(myEnv, newFreeSpace->currVa, newFreeSpace->size);
////
////				uint32 currVa = newFreeSpace->currVa;
////				for (uint32 offset = 0; offset < newFreeSpace->size; offset += PAGE_SIZE) {
////				    get_page((void*)(currVa + offset));
////				}
////
////				// return pointer to allocated memory
////				return (void*) currVa;
////			}
////
////
////
////		}
////		else{
////			//make new free space with requested size and add it to list
////			struct freeSpace *newFreeSpace;
////			newFreeSpace->currVa = uheapPageAllocBreak;
////			newFreeSpace->size = sizeNeeded;
////			LIST_INSERT_TAIL(&freeSpaces, newFreeSpace);
////			freeSpaceCounter++;
////
////			//update head
////			uint32 newBreak = uheapPageAllocBreak+sizeNeeded;
////			if(newBreak > USER_HEAP_MAX){
////				return NULL;
////			}
////			uheapPageAllocBreak = newBreak;
////			freeSpaceHead.currVa = uheapPageAllocBreak;
////
////
//////			allocate_user_mem(myEnv, newFreeSpace->currVa, newFreeSpace->size);
////
////			uint32 currVa = newFreeSpace->currVa;
////			for (uint32 offset = 0; offset < newFreeSpace->size; offset += PAGE_SIZE) {
////			    get_page((void*)(currVa + offset));
////			}
////
////			// return pointer to allocated memory
////			return (void*) currVa;
////		}
//
//    else {
//    	cprintf("DEBUG: sizeNeeded = %d bytes (%d pages)\n", sizeNeeded, sizeNeeded/PAGE_SIZE);
////        if (freeSpaceCounter != 0) {
//            struct freeSpace *tempSpace;
//            struct freeSpace *tempLargerSpace = NULL;
//
//            LIST_FOREACH_SAFE(tempSpace, &freeSpaces, freeSpace) {
//            	cprintf("DEBUG: Found free space with size = %d\n", tempSpace->size);
//                if (tempSpace->size == sizeNeeded) {
//                	cprintf("CASE 2: Exact fit\n");
//                    LIST_REMOVE(&freeSpaces, tempSpace);
////                    freeSpaceCounter--;
//
//                    sys_allocate_user_mem((uint32)tempSpace, tempSpace->size);
//
//                    uint32 currVa = (uint32)tempSpace;
////                    for (uint32 offset = 0; offset < tempSpace->size; offset += PAGE_SIZE) {
////                        get_page((void*)(currVa + offset));
////                    }
//                    cprintf("2");
//                    return (void*) currVa;
//                }
//
//                if (tempSpace->size > sizeNeeded) {
//                	if (tempLargerSpace == NULL || tempSpace->size > tempLargerSpace->size) {
//                	        tempLargerSpace = tempSpace;
//                	    }
//                }
//            }
//
//            if (tempLargerSpace != NULL) {
//            	cprintf("CASE 3: Worst fit, block size = %d\n", tempLargerSpace->size);
//                LIST_REMOVE(&freeSpaces, tempLargerSpace);
////                freeSpaceCounter--;
//
//                sys_allocate_user_mem((uint32)tempLargerSpace, tempLargerSpace->size);
//                cprintf("DEBUG: tempLargerSpace->size = %d, sizeNeeded = %d\n",
//                            tempLargerSpace->size, sizeNeeded);
//                uint32 currVa = (uint32)tempLargerSpace;
////                for (uint32 offset = 0; offset < sizeNeeded; offset += PAGE_SIZE) {
////                    get_page((void*)(currVa + offset));
////                }
//                if (tempLargerSpace->size > sizeNeeded) {
//                        struct freeSpace *leftover = (struct freeSpace*)(currVa + sizeNeeded);
//                        leftover->size = tempLargerSpace->size - sizeNeeded;
//                        LIST_INSERT_HEAD(&freeSpaces, leftover);
//                    }
//                cprintf("3");
//                return (void*) currVa;
//            }
//            else {
//            	cprintf("CASE 5: Expanding break\n");
//                // Create a new freeSpace struct at the current break
////                struct freeSpace *newFreeSpace = (struct freeSpace*) uheapPageAllocBreak;
////                get_page(newFreeSpace);
////                newFreeSpace->size = sizeNeeded;
////                LIST_INSERT_TAIL(&freeSpaces, newFreeSpace);
////                freeSpaceCounter++;
//
//                uint32 newBreak = uheapPageAllocBreak + sizeNeeded;
//                if (newBreak > USER_HEAP_MAX){
//                	cprintf("4");
//                	return NULL;
//                }
//
//                uint32 allocVa = uheapPageAllocBreak;
//                uheapPageAllocBreak = newBreak;
////                freeSpaceHead = (struct freeSpace*)uheapPageAllocBreak;
////                LIST_REMOVE(&freeSpaces, newFreeSpace);
////                uint32 currVa = (uint32)newFreeSpace;
////                for (uint32 offset = 0; offset < newFreeSpace->size; offset += PAGE_SIZE) {
////                     get_page((void*)(currVa + offset));
////                }
//                cprintf("5");
//                sys_allocate_user_mem(allocVa, sizeNeeded);
//                return (void*) allocVa;
////                return (void*) currVa;
//                // recursion remains as in original
//            }
////        }
////        else {
////            // Create a new freeSpace struct at the current break
////            struct freeSpace *newFreeSpace = (struct freeSpace*) uheapPageAllocBreak;
////            newFreeSpace->size = sizeNeeded;
////            LIST_INSERT_TAIL(&freeSpaces, newFreeSpace);
////            freeSpaceCounter++;
////
////            uint32 newBreak = uheapPageAllocBreak + sizeNeeded;
////            if (newBreak > USER_HEAP_MAX) return NULL;
////
////            uheapPageAllocBreak = newBreak;
////            freeSpaceHead->currVa = uheapPageAllocBreak;
////
////            return malloc(size); // recursion remains as in original
////        }
////    }
//
//
//
//
//
//	}
//#endif

//	if(size <= DYN_ALLOC_MAX_BLOCK_SIZE){
//		return alloc_block(size);
//	}
//
//	uint32 sizeNeeded = ROUNDUP(size, PAGE_SIZE);
//
//	if(LIST_SIZE(&freeSpaces) != 0){
//
//		struct freeSpace *iterableSpace;
//		struct freeSpace *worstSpace = NULL;
//
//
//		LIST_FOREACH_SAFE(iterableSpace, &freeSpaces, freeSpace){
//			if(iterableSpace->size == sizeNeeded){
//				struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
//				newTakenSpace->va = (uint32)iterableSpace;
//				newTakenSpace->size = iterableSpace->size;
//				LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);
//
//				LIST_REMOVE(&freeSpaces, iterableSpace);
//				sys_allocate_user_mem((uint32) iterableSpace, iterableSpace->size);
//				return (void*) iterableSpace;
//			}
//			else if(iterableSpace->size > sizeNeeded){
//				if(worstSpace == NULL || worstSpace->size < iterableSpace->size){
//					worstSpace = iterableSpace;
//				}
//
//			}
//		}
//
//		if(worstSpace != NULL){
//			struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
//			newTakenSpace->va = (uint32)worstSpace;
//			newTakenSpace->size = sizeNeeded;
//			LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);
//
//			LIST_REMOVE(&freeSpaces, worstSpace);
//
//			sys_allocate_user_mem((uint32) worstSpace, worstSpace->size);
//
//			struct freeSpace *leftOverSpace = (struct freeSpace*) ((uint32) worstSpace + sizeNeeded);
//			leftOverSpace->size = worstSpace->size - sizeNeeded;
//			LIST_INSERT_TAIL(&freeSpaces, leftOverSpace);
//
//
//			return (void*) worstSpace;
//		}
//
//
//	}
//	uint32 newBreak = uheapPageAllocBreak + sizeNeeded;
//	if(newBreak > USER_HEAP_MAX){
//		return NULL;
//	}
//
//	uint32 freeSpaceVa = uheapPageAllocBreak;
//
//	struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
//	newTakenSpace->va = freeSpaceVa;
//	newTakenSpace->size = sizeNeeded;
//	LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);
//
//	uheapPageAllocBreak = newBreak;
//
//	sys_allocate_user_mem(freeSpaceVa, sizeNeeded);
//
//	return (void*) freeSpaceVa;
/// painic("fuck");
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
//			newTakenSpace->size = sizeNeeded;
			newTakenSpace->size = worstSpace->size;
			LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);

			LIST_REMOVE(&freeSpaces, worstSpace);
//			sys_allocate_user_mem(worstSpace->va, sizeNeeded);
			sys_allocate_user_mem(worstSpace->va, worstSpace->size);

//			struct freeSpace *leftOverSpace = malloc(sizeof(struct freeSpace));
//			leftOverSpace->va = worstSpace->va + sizeNeeded;
//			leftOverSpace->size = worstSpace->size - sizeNeeded;
//			LIST_INSERT_TAIL(&freeSpaces, leftOverSpace);


			return (void*) worstSpace->va;
		}


	}
	uint32 newBreak = uheapPageAllocBreak + sizeNeeded;
	if(newBreak > USER_HEAP_MAX){
		return NULL;
	}

	uint32 freeSpaceVa = uheapPageAllocBreak;

	struct freeSpace *newTakenSpace = malloc(sizeof(struct freeSpace));
	newTakenSpace->va = freeSpaceVa;
	newTakenSpace->size = sizeNeeded;
	LIST_INSERT_TAIL(&takenSpaces, newTakenSpace);

	uheapPageAllocBreak = newBreak;

	sys_allocate_user_mem(freeSpaceVa, sizeNeeded);
//	spaceBeforeBreak = freeSpaceVa;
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
//	uint32 va = ROUNDDOWN((uint32)virtual_address, PAGE_SIZE);
	uint32 va = (uint32) virtual_address;
	if(va >= dynAllocStart && va <= dynAllocEnd){
		free_block(virtual_address);
		return;
	}
	else if(va >= uheapPageAllocStart && va <= uheapPageAllocBreak){


//		struct freeSpace *spaceToFree = (struct freeSpace*) virtual_address;

		struct freeSpace *iterableFree;
		LIST_FOREACH_SAFE(iterableFree, &takenSpaces, freeSpace){
			if(iterableFree->va == va){
//				cprintf("Enter\n");
//				if(va == spaceBeforeBreak){
////					cprintf("%d\n",uheapPageAllocBreak);
//					cprintf("before %d\n",uheapPageAllocBreak);
//					uheapPageAllocBreak = ROUNDDOWN(iterableFree->va, PAGE_SIZE);
//					cprintf("after %d\n",uheapPageAllocBreak);
//				}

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
//					cprintf("%d\n",uheapPageAllocBreak);
//					cprintf("before %d\n",uheapPageAllocBreak);
					uheapPageAllocBreak = ROUNDDOWN(newFreeSpace->va, PAGE_SIZE);
//					cprintf("after %d\n",uheapPageAllocBreak);
				}


				return;

			}

		}
		panic("don't know");








	}
	else{
		panic("INVALID ADDRESS");
	}


//    cprintf("[FREE] Called with address: %x\n", virtual_address);
//
//    uint32 va = (uint32)virtual_address;
//
//    if(va >= dynAllocStart && va <= dynAllocEnd){
//        cprintf("[FREE] Block allocator region\n");
//        free_block(virtual_address);
//        return;
//    }
//    else if(va >= uheapPageAllocStart && va <= uheapPageAllocBreak){
//        cprintf("[FREE] Page allocator region\n");
//        struct freeSpace *iterableFree;
//
//        LIST_FOREACH_SAFE(iterableFree, &takenSpaces, freeSpace){
//            cprintf("[FREE] Checking taken block at va=%x, size=%d\n", iterableFree->va, iterableFree->size);
//
//            if(iterableFree->va == va){
//                cprintf("[FREE] Found matching block!\n");
//                cprintf("[FREE] Block: va=%x, size=%d\n", iterableFree->va, iterableFree->size);
//                cprintf("[FREE] Current break: %x\n", uheapPageAllocBreak);
//
//                uint32 size = iterableFree->size;
//                cprintf("[FREE] Saved size: %d\n", size);
//
//                if((uint32)iterableFree->va + size == uheapPageAllocBreak){
//                    cprintf("[FREE] Shrinking break from %x to %x\n", uheapPageAllocBreak, iterableFree->va);
//                    uheapPageAllocBreak = (uint32)iterableFree->va;
//                }
//
//                cprintf("[FREE] Removing from takenSpaces\n");
//                LIST_REMOVE(&takenSpaces, iterableFree);
//
//                cprintf("[FREE] Creating newFreeSpace at %x\n", va);
//                struct freeSpace *newFreeSpace = (struct freeSpace*)va;
//                cprintf("[FREE] Setting size\n");
//                newFreeSpace->size = size;
//                cprintf("[FREE] Inserting to freeSpaces\n");
//                LIST_INSERT_TAIL(&freeSpaces, newFreeSpace);
//
////                uint32 alignedVa = ROUNDDOWN(va, PAGE_SIZE);
////                cprintf("[FREE] Calling sys_free_user_mem(%x, %d)\n", alignedVa, iterableFree->size);
//
//
//                cprintf("[FREE] Freeing metadata\n");
//                free(iterableFree);
//
//                cprintf("[FREE] Starting coalescing\n");
//                struct freeSpace *iterableMerge;
//                LIST_FOREACH_SAFE(iterableMerge, &freeSpaces, freeSpace){
//                    if(iterableMerge == newFreeSpace) continue;
//
//                    if((uint32)iterableMerge + iterableMerge->size == (uint32)newFreeSpace){
//                        cprintf("[FREE] Merging before\n");
//                        iterableMerge->size += newFreeSpace->size;
//                        LIST_REMOVE(&freeSpaces, newFreeSpace);
//                        newFreeSpace = iterableMerge;
//                    }
//
//                    if((uint32)newFreeSpace + newFreeSpace->size == (uint32)iterableMerge){
//                        cprintf("[FREE] Merging after\n");
//                        newFreeSpace->size += iterableMerge->size;
//                        LIST_REMOVE(&freeSpaces, iterableMerge);
//                    }
//                }
//
//                uint32 alignedVa = ROUNDDOWN(va, PAGE_SIZE);
//                cprintf("[FREE] Calling sys_free_user_mem(%x, %d)\n", alignedVa, size);
//                sys_free_user_mem(alignedVa, iterableFree->size);
//
//                cprintf("[FREE] Done!\n");
//                return;
//            }
//        }
//
//        cprintf("[FREE] Address %x not found in takenSpaces!\n", va);
//        panic("FREE: Address not found!");
//    }
//    else{
//        cprintf("[FREE] Invalid address range: %x\n", va);
//        panic("FREE: INVALID ADDRESS");
//    }






	//Comment the following line

	//panic("free() is not implemented yet...!!");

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


	size = ROUNDUP(size, PAGE_SIZE);
	uint32 start = uheapPageAllocStart;
	uint32 breakVA = uheapPageAllocBreak;
	// Search for a valid VA by probing the kernel
	for (uint32 va = start; va + size <= breakVA; va += PAGE_SIZE)
	{
		int ret = sys_create_shared_object(sharedVarName, size, isWritable, (void*)va);
		if(ret == E_NO_SHARE || ret == E_SHARED_MEM_EXISTS)
			 {
			 continue;
			 }
		uheapPageAllocStart = va + size;
			return (void*)va;
	}
	if (breakVA + size > USER_HEAP_MAX)
	{
	        return NULL;
	}
	// Expand region
	uint32 va = uheapPageAllocBreak;
	int ret = sys_create_shared_object(sharedVarName, size, isWritable, (void*)va);
	if(ret == E_NO_SHARE || ret == E_SHARED_MEM_EXISTS)
		 {
		return NULL;
		 }
	else
	{
		uheapPageAllocBreak += size;
		uheapPageAllocStart = uheapPageAllocBreak;
		return (void*)va;
	}
	return NULL;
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
	 int size = sys_size_of_shared_object(ownerEnvID, sharedVarName);
	    if (size < 0)                // E_SHARED_MEM_NOT_EXISTS
	        return NULL;

	    size = ROUNDUP(size, PAGE_SIZE);

	    uint32 start   = uheapPageAllocStart;
	    uint32 breakVA = uheapPageAllocBreak;

	    // Search for suitable virtual address
	    for (uint32 va = start; va + size <= breakVA; va += PAGE_SIZE)
	    {
	        int id = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)va);
	        if (id >= 0)             // success
	        {
	            uheapPageAllocStart = va + size;

	            return (void*)va;
	        }
	        // on error: try next VA
	    }
	    uint32 va = uheapPageAllocBreak;
	       int id = sys_get_shared_object(ownerEnvID, sharedVarName, (void*)va);
	       if (id >= 0)
	       {
	           uheapPageAllocBreak += size;
	           uheapPageAllocStart  = uheapPageAllocBreak;


	           return (void*)va;
	       }
	    // No suitable space found
	    return NULL;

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
}


//==================================================================================//
//========================== MODIFICATION FUNCTIONS ================================//
//==================================================================================//
