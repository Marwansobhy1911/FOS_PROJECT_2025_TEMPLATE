#include <inc/memlayout.h>
#include "shared_memory_manager.h"

#include <inc/mmu.h>
#include <inc/error.h>
#include <inc/string.h>
#include <inc/assert.h>
#include <inc/queue.h>
#include <inc/environment_definitions.h>

#include <kern/proc/user_environment.h>
#include <kern/trap/syscall.h>
#include "kheap.h"
#include "memory_manager.h"

//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//===========================
// [1] INITIALIZE SHARES:
//===========================
//Initialize the list and the corresponding lock
void sharing_init()
{
#if USE_KHEAP
	LIST_INIT(&AllShares.shares_list) ;
	init_kspinlock(&AllShares.shareslock, "shares lock");
	//init_sleeplock(&AllShares.sharessleeplock, "shares sleep lock");
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//=========================
// [2] Find Share Object:
//=========================
//Search for the given shared object in the "shares_list"
//Return:
//	a) if found: ptr to Share object
//	b) else: NULL
struct Share* find_share(int32 ownerID, char* name)
{
#if USE_KHEAP
	struct Share * ret = NULL;
	bool wasHeld = holding_kspinlock(&(AllShares.shareslock));
	if (!wasHeld)
	{
		acquire_kspinlock(&(AllShares.shareslock));
	}
	{
		struct Share * shr ;
		LIST_FOREACH(shr, &(AllShares.shares_list))
		{
			//cprintf("shared var name = %s compared with %s\n", name, shr->name);
			if(shr->ownerID == ownerID && strcmp(name, shr->name)==0)
			{
				//cprintf("%s found\n", name);
				ret = shr;
				break;
			}
		}
	}
	if (!wasHeld)
	{
		release_kspinlock(&(AllShares.shareslock));
	}
	return ret;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//==============================
// [3] Get Size of Share Object:
//==============================
int size_of_shared_object(int32 ownerID, char* shareName)
{
	// This function should return the size of the given shared object
	// RETURN:
	//	a) If found, return size of shared object
	//	b) Else, return E_SHARED_MEM_NOT_EXISTS
	//
	struct Share* ptr_share = find_share(ownerID, shareName);
	if (ptr_share == NULL)
		return E_SHARED_MEM_NOT_EXISTS;
	else
		return ptr_share->size;

	return 0;
}
//===========================================================


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=====================================
// [1] Alloc & Initialize Share Object:
//=====================================
//Allocates a new shared object and initialize its member
//It dynamically creates the "framesStorage"
//Return: allocatedObject (pointer to struct Share) passed by reference
struct Share* alloc_share(int32 ownerID, char* shareName, uint32 size, uint8 isWritable)
{
#if USE_KHEAP
	void* MYNULL= NULL;
	uint32 MASK=0x7FFFFFFF;
	uint32 sizes=sizeof(struct Share);
	if (!(size ^ 0))
			return MYNULL;
	if (ownerID<0)
		return MYNULL;
	if (!((uint32)shareName^0))
			return MYNULL;
	if (isWritable&~1)
		return MYNULL;
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #1 alloc_share
	//Your code is here
	//Comment the following line
	//panic("alloc_share() is not implemented yet...!!");
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #1 alloc_share
	//Your code is here
	//Comment the following line
	//panic("alloc_share() is not implemented yet...!!");
	struct Share*tocheackshare=(struct Share*)kmalloc(sizes);
	if (!((uint32)tocheackshare^0))
		return MYNULL;
	else
	{
		struct Share*torutrn=tocheackshare;
		uint32 torutrnva=(uint32)torutrn;
		torutrn->ID=torutrnva&MASK;
		uint32 numofpages=ROUNDUP(size,PAGE_SIZE);
		uint32 nums=numofpages/PAGE_SIZE;
		uint32 sizess=sizeof(struct FrameInfo*);
		uint32 numss=nums*sizess;
		torutrn->framesStorage=(struct FrameInfo**)kmalloc(numss);
		if (!((uint32)torutrn->framesStorage^0))
		{
			kfree(torutrn);
				return MYNULL;
		}
		torutrn->isWritable=isWritable;
		strncpy(torutrn->name,shareName,64);
		torutrn->name[63]='\0';
		torutrn->references=1;
		torutrn->size=size;
		memset(torutrn->framesStorage,0,numss);
		torutrn->ownerID=ownerID;
return torutrn;
	}
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//=========================
// [4] Create Share Object:
//=========================
int create_shared_object(int32 ownerID, char* shareName, uint32 size, uint8 isWritable, void* virtual_address)
{
#if USE_KHEAP
	struct Env* myenv = get_cpu_proc(); //The calling environment
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #3 create_shared_object
	//Your code is here
	//Comment the following line
	//panic("create_shared_object() is not implemented yet...!!");
	// This function should create the shared object at the given virtual address with the given size
	// and return the ShareObjectID
	// RETURN:
	//	a) ID of the shared object (its VA after masking out its msb) if success
	//	b) E_SHARED_MEM_EXISTS if the shared object already exists
	//	c) E_NO_SHARE if failed to create a shared object
	if (ownerID<0)
		return -14;
	if (!((uint32)shareName^0))
		return -14;
	if (!(size ^ 0))
		return -14;
	if (isWritable&~1)
		return -14;
	struct Share*ifexaect=find_share(ownerID,shareName);
	if (!(!((uint32)ifexaect^0)))
	{

		return -15;
	}
	struct Share*ifalloc=alloc_share(ownerID,shareName,size,isWritable);
	if (!((uint32)ifalloc^0))
	{
			return -14;
	}
	else
	{
		uint32 Myper=PERM_WRITEABLE;
		Myper=Myper|PERM_USER;
		uint32 rounded=ROUNDUP(size,PAGE_SIZE);
		uint32 myva=(uint32) virtual_address;
		uint32 Numofframes=rounded/PAGE_SIZE;
		uint32 countwhile=0;
		uint32 countfree=0;
		while(countwhile<Numofframes)
		{
		struct FrameInfo*frames;
		allocate_frame(&frames);
			map_frame(myenv->env_page_directory,frames,myva,Myper);
			ifalloc->framesStorage[countwhile]=frames;
			myva=myva+PAGE_SIZE;
		countwhile=countwhile+1;
		}
		uint32 vaid=ifalloc->ID;

		if (!holding_kspinlock(&AllShares.shareslock))
			acquire_kspinlock(&AllShares.shareslock);
		LIST_INSERT_TAIL(&AllShares.shares_list,ifalloc);
		if (holding_kspinlock(&AllShares.shareslock))
			release_kspinlock(&AllShares.shareslock);
		return vaid;
	}
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}


//======================
// [5] Get Share Object:
//======================
int get_shared_object(int32 ownerID, char* shareName, void* virtual_address)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.IM#3] SHARED MEMORY - #5 get_shared_object
	//Your code is here
	//Comment the following line
//	panic("get_shared_object() is not implemented yet...!!");

	struct Env* myenv = get_cpu_proc(); //The calling environment

	// 	This function should share the required object in the heap of the current environment
	//	starting from the given virtual_address with the specified permissions of the object: read_only/writable
	// 	and return the ShareObjectID
	// RETURN:
	//	a) ID of the shared object (its VA after masking out its msb) if success
	//	b) E_SHARED_MEM_NOT_EXISTS if the shared object is not exists
	struct Share*ifexaect=find_share(ownerID,shareName);
	if (!((uint32)ifexaect^0))
	{
	return -16;
	}
	int size=size_of_shared_object(ownerID,shareName);
	int rounded=ROUNDUP(size,PAGE_SIZE);
	int realsize=rounded/PAGE_SIZE;
	uint32 per=PERM_USER;
	per = ifexaect->isWritable ? (per|PERM_WRITEABLE): per;
    uint32 curva=(uint32) virtual_address;
int count=0;
int inc=1;
while (count<realsize)
{
map_frame(myenv->env_page_directory,ifexaect->framesStorage[count],curva,per);
curva+=PAGE_SIZE;
count+=inc;
}
if (!holding_kspinlock(&AllShares.shareslock))
		acquire_kspinlock(&AllShares.shareslock);
	ifexaect->references=ifexaect->references+inc;
	if (holding_kspinlock(&AllShares.shareslock))
		release_kspinlock(&AllShares.shareslock);
	return ifexaect->ID;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}
//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=========================
// [1] Delete Share Object:
//=========================
//delete the given shared object from the "shares_list"
//it should free its framesStorage and the share object itself
void free_share(struct Share* ptrShare)
{
#if USE_KHEAP
	if (ptrShare==NULL)
		return;
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - free_share
	//Your code is here
	//Comment the following line
	//panic("free_share() is not implemented yet...!!");
	else
	{
		if (!holding_kspinlock(&AllShares.shareslock))
				acquire_kspinlock(&AllShares.shareslock);
		LIST_REMOVE(&AllShares.shares_list,ptrShare);
		if (holding_kspinlock(&AllShares.shareslock))
			release_kspinlock(&AllShares.shareslock);
		   int counter = 0;
		    int countfree = ptrShare->size / PAGE_SIZE;
		    kfree(ptrShare->framesStorage);
		    kfree(ptrShare);
	}
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//=========================
// [2] Free Share Object:
//=========================
int delete_shared_object(int32 sharedObjectID, void *startVA)
{
#if USE_KHEAP
	//TODO: [PROJECT'25.BONUS#5] EXIT #2 - delete_shared_object
	//Your code is here
	//Comment the following line
	//panic("delete_shared_object() is not implemented yet...!!");

	struct Env* myenv = get_cpu_proc(); //The calling environment

	// This function should free (delete) the shared object from the User Heapof the current environment
	// If this is the last shared env, then the "frames_store" should be cleared and the shared object should be deleted
	// RETURN:
	//	a) 0 if success
	//	b) E_SHARED_MEM_NOT_EXISTS if the shared object is not exists

	// Steps:
	//	1) Get the shared object from the "shares" array (use get_share_object_ID())
	//	2) Unmap it from the current environment "myenv"
	//	3) If one or more table becomes empty, remove it
	//	4) Update references
	//	5) If this is the last share, delete the share object (use free_share())
	//	6) Flush the cache "tlbflush()"
	struct Share*shared;
	int found=-1;
	if (!holding_kspinlock(&AllShares.shareslock))
		acquire_kspinlock(&AllShares.shareslock);
	LIST_FOREACH(shared,&AllShares.shares_list)
	{
		if (shared->ID==sharedObjectID)
		{
			found=found*-1;
		break;
		}
	}
		if (holding_kspinlock(&AllShares.shareslock))
			release_kspinlock(&AllShares.shareslock);
	if (found==-1||shared==NULL)
	{
		return E_SHARED_MEM_NOT_EXISTS;
	}
	else
	{
	int neg=-1;
	int zero=0;
	int i=0;
	int plus=1;
	uint32*ptr;
	uint32 frames=ROUNDUP(shared->size,PAGE_SIZE)/PAGE_SIZE;
	uint32 va=ROUNDDOWN((uint32)startVA,PAGE_SIZE);
	while(i<frames)
		{
		get_page_table(myenv->env_page_directory,va,&ptr);
		unmap_frame(myenv->env_page_directory,va);
		uint32* check=ptr;
		uint32 stop=PAGE_SIZE/4;
			bool f=1;
		for (int j=zero;j<stop;++j)
		{
			if (check[j]&PERM_PRESENT)
			{
				f=0;
			}
			if (f==0)
				break;
		}

		if (f)
		{
			pd_clear_page_dir_entry(myenv->env_page_directory,va);
			kfree(ptr);
		}
		va=va+PAGE_SIZE;
		i=i+plus;
		}
		if (!holding_kspinlock(&AllShares.shareslock))
			acquire_kspinlock(&AllShares.shareslock);
		shared->references=shared->references+neg;
		int comper=shared->references;
		if (holding_kspinlock(&AllShares.shareslock))
			release_kspinlock(&AllShares.shareslock);
		if (comper==zero)
			free_share(shared);
		    tlbflush();
		return 0;
	}
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}
