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

		pageAllocatorSpaceSize = USER_HEAP_MAX - uheapPageAllocStart;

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
#if USE_KHEAP
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'25.IM#2] USER HEAP - #1 malloc
	//Your code is here

	if(size > pageAllocatorSpaceSize){
		return NULL;
	}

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
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//=================================
// [2] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{
//	//TODO: [PROJECT'25.IM#2] USER HEAP - #3 free
//	//Your code is here
#if USE_KHEAP

	if(virtual_address == NULL){
		return;
	}

	uint32 va = (uint32) virtual_address;
	if(va >= dynAllocStart && va <= dynAllocEnd){
		free_block(virtual_address);
		return;
	}
	else{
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
//				if(ROUNDUP(newFreeSpace->va + newFreeSpace->size, PAGE_SIZE) == uheapPageAllocBreak){
//
//					uheapPageAllocBreak = ROUNDDOWN(newFreeSpace->va, PAGE_SIZE);
//				}
				int changed = 1;
				while(changed){
					changed = 0;
					struct freeSpace *forBreak;
					LIST_FOREACH_SAFE(forBreak, &freeSpaces, freeSpace){
						if(forBreak->va + forBreak->size == uheapPageAllocBreak){
							uheapPageAllocBreak = ROUNDDOWN(forBreak->va, PAGE_SIZE);
							LIST_REMOVE(&freeSpaces, forBreak);
							free(forBreak);
							changed = 1;
							break;
						}
					}
				}
				return;

			}
		}
		panic("INVALID ADDRESS");
	}
#else
	panic("not handled when KERN HEAP is disabled");
#endif
	//Comment the following line

	//panic("free() is not implemented yet...!!");

}
//=================================
// [3] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
#if USE_KHEAP
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #2 smalloc
	//Your code is here
	//Comment the following line
	//panic("smalloc() is not implemented yet...!!");
	uheap_init();
	if (size == 0)
		return NULL;
	if (size > USER_HEAP_MAX)
		return NULL;
	char *zero="0";
	int zeroz=strtol(zero,NULL,10);
if (uheap_initial_start==zeroz)
	uheap_initial_start=uheapPageAllocStart;
	uint32 needed=ROUNDUP(size,PAGE_SIZE);
	uint32 framecount = needed/PAGE_SIZE;
	if (needed==0)
		return NULL;
	if (needed > USER_HEAP_MAX)
		return NULL;
	struct freeSpace *i;
	struct freeSpace *excat=NULL;
	struct freeSpace *worst=NULL;
	LIST_FOREACH(i,&freeSpaces)
	{
if (i->size==needed)
{
	excat=i;
}
if (excat!=NULL)
	break;
if (i->size > needed)
{
if (worst==NULL||i->size > worst->size)
worst=i;
}
	}
if (excat!=NULL)
{
	if (excat->va < uheap_initial_start ||excat->va+ needed >USER_HEAP_MAX  )
       return NULL;
	else
	{
		int c=sys_create_shared_object(sharedVarName,needed,isWritable,(void*)excat->va);
		if (c <0)
			return NULL;
		else
		{

			uint32 ind=(excat->va-munses)>>12;
			shared[ind]=c;
			excat->size=needed;
			LIST_REMOVE(&freeSpaces,excat);
			LIST_INSERT_TAIL(&takenSpaces,excat);
			return (void*)excat->va;
		}
	}
}
if (worst!=NULL)
{
	uint32 osize=worst->size;
	uint32 ova=worst->va;
		int c=sys_create_shared_object(sharedVarName,needed,isWritable,(void*)ova);
				if (c <0)
					return NULL;
				else
				{
					uint32 ind=(worst->va-munses)>>12;
					shared[ind]=c;
					LIST_REMOVE(&freeSpaces,worst);
					worst->size=needed;
					LIST_INSERT_TAIL(&takenSpaces,worst);
					if (osize > needed)
					{
						uint32 s=sizeof(struct freeSpace);
						struct freeSpace*l=malloc(s);
						if (l)
						{
							l->va=needed+ova;
							l->size=osize-needed;
							LIST_INSERT_TAIL(&freeSpaces,l);
						}

					}
					return (void*)ova;
				}
	}

if (uheapPageAllocBreak>USER_HEAP_MAX - needed)
return NULL;
else {
	uint32 newalloc=uheapPageAllocBreak;
	uint32 nb=newalloc+needed;
	if (nb > USER_HEAP_MAX)
		return NULL;
	else{
		int c=sys_create_shared_object(sharedVarName,needed,isWritable,(void*)newalloc);
					if (c <0)
						return NULL;
					else
					{
						uint32 ind=(newalloc-munses)>>12;
						shared[ind]=c;
							uint32 s=sizeof(struct freeSpace);
					struct freeSpace*q=malloc(s);
					if (!q)
					{
						sys_free_user_mem(newalloc,needed);
						uheapPageAllocBreak=newalloc;
						return NULL;
					}
					else
					{
						q->va=newalloc;
						q->size=needed;
						LIST_INSERT_TAIL(&takenSpaces,q);
						uheapPageAllocBreak=newalloc+needed;
						uint32 mod=newalloc%PAGE_SIZE;

						return (void*)newalloc;
					}
	}
	}
}
return NULL;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//========================================
// [4] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{
#if USE_KHEAP
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #4 sget
	//Your code is here
	//Comment the following line
	//panic("sget() is not implemented yet...!!");
	if (ownerEnvID<0)
		return NULL;
	if (sharedVarName==NULL)
		return NULL;
	char *zero="0";
		int zeroz=strtol(zero,NULL,10);
	if (uheap_initial_start==zeroz)
		uheap_initial_start=uheapPageAllocStart;
	int sizes=sys_size_of_shared_object(ownerEnvID,sharedVarName);
	if (sizes <zeroz)
		return NULL;
	uint32 needed=ROUNDUP(sizes,PAGE_SIZE);
	if (needed==zeroz||needed>USER_HEAP_MAX)
		return NULL;
	struct freeSpace *i;
	struct freeSpace *excat=NULL;
	struct freeSpace *worst=NULL;

	LIST_FOREACH(i,&freeSpaces)
	{
		if (i->size==needed)
		{
			excat=i;
		}
		if (excat!=NULL)
			break;
		if (i->size > needed)
		{
		if (worst==NULL||i->size > worst->size)
		worst=i;
		}
	}
	if (excat!=NULL)
	{

			int c=sys_get_shared_object(ownerEnvID,sharedVarName,(void*)excat->va);
			if (c <0)
				return NULL;
			else
			{
				uint32 ind=(excat->va-munses)>>12;
				shared[ind]=c;
				excat->size=needed;
				LIST_REMOVE(&freeSpaces,excat);
				LIST_INSERT_TAIL(&takenSpaces,excat);
				return (void*)excat->va;
			}
		}

	if (worst!=NULL)
	{
		uint32 osize=worst->size;
		uint32 ova=worst->va;
			int c=sys_get_shared_object(ownerEnvID,sharedVarName,(void*)ova);
					if (c <0)
						return NULL;
					else
					{
						uint32 ind=(worst->va-munses)>>12;
						shared[ind]=c;
						LIST_REMOVE(&freeSpaces,worst);
						worst->size=needed;
						LIST_INSERT_TAIL(&takenSpaces,worst);
						if (osize > needed)
						{
							uint32 s=sizeof(struct freeSpace);
							struct freeSpace*l=malloc(s);
							if (l)
							{
								l->va=needed+ova;
								l->size=osize-needed;
								LIST_INSERT_TAIL(&freeSpaces,l);
							}

						}
						return (void*)ova;
					}
		}

	if (uheapPageAllocBreak>USER_HEAP_MAX - needed)
	return NULL;
	else {
		uint32 newalloc=uheapPageAllocBreak;
		uint32 nb=newalloc+needed;
		if (nb > USER_HEAP_MAX)
			return NULL;
		else{
			int c=sys_get_shared_object(ownerEnvID,sharedVarName,(void*)newalloc);
						if (c <0)
							return NULL;
						else
						{
							uint32 ind=(newalloc-munses)>>12;
												shared[ind]=c;
								uint32 s=sizeof(struct freeSpace);
						struct freeSpace*q=malloc(s);
						if (!q)
						{
							sys_free_user_mem(newalloc,needed);
							uheapPageAllocBreak=newalloc;
							return NULL;
						}
						else
						{
							q->va=newalloc;
							q->size=needed;
							LIST_INSERT_TAIL(&takenSpaces,q);
							uheapPageAllocBreak=newalloc+needed;
							return (void*)newalloc;
						}
		}
		}
	}
	return NULL;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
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
#if USE_KHEAP
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================
//	if(virtual_address == NULL){
//		return malloc(new_size);
//	}
//
//	if(new_size == 0){
//		free(virtual_address);
//		return NULL;
//	}
//
//	uint32 va = ROUNDDOWN((uint32)virtual_address, PAGE_SIZE);
//
//	struct freeSpace *vaSpace;
//
//	LIST_FOREACH_SAFE(vaSpace, &takenSpaces, freeSpace){
//		if(vaSpace->va == va){
//			break;
//		}
//	}
//
//	if(vaSpace == NULL || vaSpace->va != va){
//		return NULL;
//	}
//
//	uint32 copyData = 0;
//
//	if(vaSpace->size <= new_size){
//		copyData = vaSpace->size;
//	}
//	else{
//		copyData = new_size;
//	}
//
//	void *newSpace = malloc(new_size);
//
//	if(newSpace == NULL){
//		return NULL;
//	}
//
//
//	sys_move_user_mem((uint32)va, (uint32)newSpace, copyData);
//
//	free((void*)va);
//
//	return (void*)newSpace;

	 if (virtual_address == NULL)
	        return malloc(new_size);

	    if (new_size == 0) {
	        free(virtual_address);
	        return NULL;
	    }

	    uint32 needed = ROUNDUP(new_size, PAGE_SIZE);

	    struct freeSpace *old = NULL;
	    struct freeSpace *it;
	    LIST_FOREACH(it, &takenSpaces) {
	        if (it->va == (uint32)virtual_address) {
	            old = it;
	            break;
	        }
	    }

	    if (old == NULL)
	        return NULL;

	    uint32 old_size = old->size;

	    if (needed <= old_size)
	        return virtual_address;

	    uint32 after_va = old->va + old_size;
	    struct freeSpace *free_after = NULL;

	    LIST_FOREACH(it, &freeSpaces) {
	        if (it->va == after_va) {
	            free_after = it;
	            break;
	        }
	    }

	    if (free_after != NULL && free_after->size >= (needed - old_size)) {

	        uint32 grow = needed - old_size;

	        free_after->va += grow;
	        free_after->size -= grow;

	        old->size = needed;

	        if (free_after->size == 0)
	            LIST_REMOVE(&freeSpaces, free_after);

	        return virtual_address;
	    }

	    void *new_va = malloc(needed);
	    if (new_va == NULL)
	        return NULL;

	    sys_move_user_mem((uint32)virtual_address,
	                      (uint32)new_va,
	                      old_size);

	    free(virtual_address);

	    return new_va;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
	//panic("realloc() is not implemented yet...!!");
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
#if USE_KHEAP
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - sfree
	//Your code is here
	//Comment the following line
//	panic("sfree() is not implemented yet...!!");

	//	1) you should find the ID of the shared variable at the given address
	//	2) you need to call sys_freeSharedObject()

	if (virtual_address==NULL)
		return;
	if ((uint32)virtual_address < munses || (uint32)virtual_address>= USER_HEAP_MAX)
		panic("NOT shared");
uint32 myva=ROUNDDOWN((uint32)virtual_address,PAGE_SIZE);
	uint32 index=(myva-munses)>>12;
	int id=shared[index];
	if (id==0)
		panic("NO shared");
	shared[index]=0;
	sys_delete_shared_object(id,(void*)myva);
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}


//==================================================================================//
//========================== MODIFICATION FUNCTIONS ================================//
//==================================================================================//
