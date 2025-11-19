/*
 * fault_handler.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include "trap.h"
#include <kern/proc/user_environment.h>
#include <kern/cpu/sched.h>
#include <kern/cpu/cpu.h>
#include <kern/disk/pagefile_manager.h>
#include <kern/mem/memory_manager.h>
#include <kern/mem/kheap.h>

//2014 Test Free(): Set it to bypass the PAGE FAULT on an instruction with this length and continue executing the next one
// 0 means don't bypass the PAGE FAULT
uint8 bypassInstrLength = 0;

//===============================
// REPLACEMENT STRATEGIES
//===============================
//2020
void setPageReplacmentAlgorithmLRU(int LRU_TYPE) {
	assert(
			LRU_TYPE == PG_REP_LRU_TIME_APPROX || LRU_TYPE == PG_REP_LRU_LISTS_APPROX);
	_PageRepAlgoType = LRU_TYPE;
}
void setPageReplacmentAlgorithmCLOCK() {
	_PageRepAlgoType = PG_REP_CLOCK;
}
void setPageReplacmentAlgorithmFIFO() {
	_PageRepAlgoType = PG_REP_FIFO;
}
void setPageReplacmentAlgorithmModifiedCLOCK() {
	_PageRepAlgoType = PG_REP_MODIFIEDCLOCK;
}
/*2018*/void setPageReplacmentAlgorithmDynamicLocal() {
	_PageRepAlgoType = PG_REP_DYNAMIC_LOCAL;
}
/*2021*/void setPageReplacmentAlgorithmNchanceCLOCK(int PageWSMaxSweeps) {
	_PageRepAlgoType = PG_REP_NchanceCLOCK;
	page_WS_max_sweeps = PageWSMaxSweeps;
}
/*2024*/void setFASTNchanceCLOCK(bool fast) {
	FASTNchanceCLOCK = fast;
}
;
/*2025*/void setPageReplacmentAlgorithmOPTIMAL() {
	_PageRepAlgoType = PG_REP_OPTIMAL;
}
;

//2020
uint32 isPageReplacmentAlgorithmLRU(int LRU_TYPE) {
	return _PageRepAlgoType == LRU_TYPE ? 1 : 0;
}
uint32 isPageReplacmentAlgorithmCLOCK() {
	if (_PageRepAlgoType == PG_REP_CLOCK)
		return 1;
	return 0;
}
uint32 isPageReplacmentAlgorithmFIFO() {
	if (_PageRepAlgoType == PG_REP_FIFO)
		return 1;
	return 0;
}
uint32 isPageReplacmentAlgorithmModifiedCLOCK() {
	if (_PageRepAlgoType == PG_REP_MODIFIEDCLOCK)
		return 1;
	return 0;
}
/*2018*/uint32 isPageReplacmentAlgorithmDynamicLocal() {
	if (_PageRepAlgoType == PG_REP_DYNAMIC_LOCAL)
		return 1;
	return 0;
}
/*2021*/uint32 isPageReplacmentAlgorithmNchanceCLOCK() {
	if (_PageRepAlgoType == PG_REP_NchanceCLOCK)
		return 1;
	return 0;
}
/*2021*/uint32 isPageReplacmentAlgorithmOPTIMAL() {
	if (_PageRepAlgoType == PG_REP_OPTIMAL)
		return 1;
	return 0;
}

//===============================
// PAGE BUFFERING
//===============================
void enableModifiedBuffer(uint32 enableIt) {
	_EnableModifiedBuffer = enableIt;
}
uint8 isModifiedBufferEnabled() {
	return _EnableModifiedBuffer;
}

void enableBuffering(uint32 enableIt) {
	_EnableBuffering = enableIt;
}
uint8 isBufferingEnabled() {
	return _EnableBuffering;
}

void setModifiedBufferLength(uint32 length) {
	_ModifiedBufferLength = length;
}
uint32 getModifiedBufferLength() {
	return _ModifiedBufferLength;
}

//===============================
// FAULT HANDLERS
//===============================

//==================
// [0] INIT HANDLER:
//==================
void fault_handler_init() {
	//setPageReplacmentAlgorithmLRU(PG_REP_LRU_TIME_APPROX);
	//setPageReplacmentAlgorithmOPTIMAL();
	setPageReplacmentAlgorithmCLOCK();
	//setPageReplacmentAlgorithmModifiedCLOCK();
	enableBuffering(0);
	enableModifiedBuffer(0);
	setModifiedBufferLength(1000);
}
//==================
// [1] MAIN HANDLER:
//==================
/*2022*/
uint32 last_eip = 0;
uint32 before_last_eip = 0;
uint32 last_fault_va = 0;
uint32 before_last_fault_va = 0;
int8 num_repeated_fault = 0;
extern uint32 sys_calculate_free_frames();

struct Env* last_faulted_env = NULL;
void fault_handler(struct Trapframe *tf) {
	/******************************************************/
	// Read processor's CR2 register to find the faulting address
	uint32 fault_va = rcr2();
	//cprintf("************Faulted VA = %x************\n", fault_va);
	//	print_trapframe(tf);
	/******************************************************/

	//If same fault va for 3 times, then panic
	//UPDATE: 3 FAULTS MUST come from the same environment (or the kernel)
	struct Env* cur_env = get_cpu_proc();
	if (last_fault_va == fault_va && last_faulted_env == cur_env) {
		num_repeated_fault++;
		if (num_repeated_fault == 3) {
			print_trapframe(tf);
			panic(
					"Failed to handle fault! fault @ at va = %x from eip = %x causes va (%x) to be faulted for 3 successive times\n",
					before_last_fault_va, before_last_eip, fault_va);
		}
	} else {
		before_last_fault_va = last_fault_va;
		before_last_eip = last_eip;
		num_repeated_fault = 0;
	}
	last_eip = (uint32) tf->tf_eip;
	last_fault_va = fault_va;
	last_faulted_env = cur_env;
	/******************************************************/
	//2017: Check stack overflow for Kernel
	int userTrap = 0;
	if ((tf->tf_cs & 3) == 3) {
		userTrap = 1;
	}
	if (!userTrap) {
		struct cpu* c = mycpu();
		//cprintf("trap from KERNEL\n");
		if (cur_env
				&& fault_va
						>= (uint32) cur_env->kstack&& fault_va < (uint32)cur_env->kstack + PAGE_SIZE)
			panic("User Kernel Stack: overflow exception!");
		else if (fault_va
				>= (uint32) c->stack&& fault_va < (uint32)c->stack + PAGE_SIZE)
			panic("Sched Kernel Stack of CPU #%d: overflow exception!",
					c - CPUS);
#if USE_KHEAP
		if (fault_va >= KERNEL_HEAP_MAX)
			panic("Kernel: heap overflow exception!");
#endif
	}
	//2017: Check stack underflow for User
	else {
		//cprintf("trap from USER\n");
		if (fault_va >= USTACKTOP && fault_va < USER_TOP)
			panic("User: stack underflow exception!");
	}

	//get a pointer to the environment that caused the fault at runtime
	//cprintf("curenv = %x\n", curenv);
	struct Env* faulted_env = cur_env;
	if (faulted_env == NULL) {
		cprintf("\nFaulted VA = %x\n", fault_va);
		print_trapframe(tf);
		panic("faulted env == NULL!");
	}
	//check the faulted address, is it a table or not ?
	//If the directory entry of the faulted address is NOT PRESENT then
	if ((faulted_env->env_page_directory[PDX(fault_va)] & PERM_PRESENT)
			!= PERM_PRESENT) {
		faulted_env->tableFaultsCounter++;
		table_fault_handler(faulted_env, fault_va);
	} else {
		if (userTrap) {
			/*============================================================================================*/
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #2 Check for invalid pointers
			//(e.g. pointing to unmarked user heap page, kernel or wrong access rights),
			//your code is here
			// Check kernel space
			if (fault_va >= KERNEL_BASE) {
				env_exit();
			}

			// Check UNMARKED page in user heap (PERM_UHPAGE)
			int perms = pt_get_page_permissions(faulted_env->env_page_directory,
					fault_va);

			if (perms == -1) {
				env_exit();
			}

			int present_bit = (perms & PERM_PRESENT);
			int user_bit = (perms & PERM_USER);

			if (present_bit && !user_bit) {
				env_exit();
			}

			int uhpage_bit = (perms & PERM_UHPAGE);
			if (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX) {
				if (!uhpage_bit) {
					env_exit();
				}
			}

			// Check exist page with read-only permission
			int write_bit = (perms & PERM_WRITEABLE);
			// tf->tf_err & 0x2 = 1 if fault caused by write
			int err = (tf->tf_err & 0x2);
			if (err && present_bit && !(write_bit)) {
				env_exit();
			}

			/*============================================================================================*/
		}

		/*2022: Check if fault due to Access Rights */
		int perms = pt_get_page_permissions(faulted_env->env_page_directory,
				fault_va);
		if (perms & PERM_PRESENT)
			panic(
					"Page @va=%x is exist! page fault due to violation of ACCESS RIGHTS\n",
					fault_va);
		/*============================================================================================*/

		// we have normal page fault =============================================================
		faulted_env->pageFaultsCounter++;

//				cprintf("[%08s] user PAGE fault va %08x\n", faulted_env->prog_name, fault_va);
//				cprintf("\nPage working set BEFORE fault handler...\n");
//				env_page_ws_print(faulted_env);
		//int ffb = sys_calculate_free_frames();

		if (isBufferingEnabled()) {
			__page_fault_handler_with_buffering(faulted_env, fault_va);
		} else {
			page_fault_handler(faulted_env, fault_va);
		}

		//		cprintf("\nPage working set AFTER fault handler...\n");
		//		env_page_ws_print(faulted_env);
		//		int ffa = sys_calculate_free_frames();
		//		cprintf("fault handling @%x: difference in free frames (after - before = %d)\n", fault_va, ffa - ffb);
	}

	/*************************************************************/
	//Refresh the TLB cache
	tlbflush();
	/*************************************************************/
}

//=========================
// [2] TABLE FAULT HANDLER:
//=========================
void table_fault_handler(struct Env * curenv, uint32 fault_va) {
	//panic("table_fault_handler() is not implemented yet...!!");
	//Check if it's a stack page
	uint32* ptr_table;
#if USE_KHEAP
	{
		ptr_table = create_page_table(curenv->env_page_directory,
				(uint32) fault_va);
	}
#else
	{
		__static_cpt(curenv->env_page_directory, (uint32)fault_va, &ptr_table);
	}
#endif
}

//=========================
// [3] PAGE FAULT HANDLER:
//=========================
/* Calculate the number of page faults according th the OPTIMAL replacement strategy
 * Given:
 * 	1. Initial Working Set List (that the process started with)
 * 	2. Max Working Set Size
 * 	3. Page References List (contains the stream of referenced VAs till the process finished)
 *
 * 	IMPORTANT: This function SHOULD NOT change any of the given lists
 */
void delete_WS_and_Ref(struct WS_List *tempWS, struct PageRef_List *tempRef)
{
//	panic("delete_WS_and_Ref() is not implemented yet...!!");
    // =========================
    // 1) Delete temp Working Set
    // =========================
    struct WorkingSetElement *elem, *nextElem;

    elem = LIST_FIRST(tempWS);
    while (elem != NULL)
    {
        nextElem = LIST_NEXT(elem);
        LIST_REMOVE(tempWS, elem);
        kfree((void*)elem);   // free shadow element
        elem = nextElem;
    }

    // Initialize empty WS list after deletion
    LIST_INIT(tempWS);


    struct PageRefElement *ref, *nextRef;

    ref = LIST_FIRST(tempRef);
    while (ref != NULL)
    {
        nextRef = LIST_NEXT(ref);
        LIST_REMOVE(tempRef, ref);
        kfree((void*)ref);
        ref = nextRef;
    }

    // Initialize empty reference list
    LIST_INIT(tempRef);
}
struct VictimData{
	uint32 va;
	int FAppearance;
};
int get_optimal_num_faults(struct WS_List *initWorkingSet, int maxWSSize,
		struct PageRef_List *pageReferences) {
	//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #2 get_optimal_num_faults
	//Your code is here
	//panic("get_optimal_num_faults() is not implemented yet...!!");
	struct WS_List temp_WS;
	struct PageRef_List temp_ref;
	LIST_INIT(&temp_WS);
	LIST_INIT(&temp_ref);
	struct WorkingSetElement *origWS;
	LIST_FOREACH(origWS, initWorkingSet)//
	{
		struct WorkingSetElement *shadow = (struct WorkingSetElement*) kmalloc(
				sizeof(struct WorkingSetElement));

		shadow->virtual_address = origWS->virtual_address;
		shadow->sweeps_counter = 0;

		LIST_INSERT_TAIL(&temp_WS, shadow);
	}

	struct PageRefElement *origRef;
	LIST_FOREACH(origRef, pageReferences)
	{
		struct PageRefElement *shadowRef = (struct PageRefElement*) kmalloc(
				sizeof(struct PageRefElement));

		shadowRef->virtual_address = origRef->virtual_address;

		LIST_INSERT_TAIL(&temp_ref, shadowRef);
	}

	int numOfFault=0;
	struct PageRefElement * checker= LIST_FIRST(&(temp_ref));
	int init_size=LIST_SIZE(&(temp_WS));
	int www = LIST_SIZE(initWorkingSet);

	cprintf("init_size: %d\n",init_size);
	cprintf("init_si: %d",www);

	if(init_size <maxWSSize){
		numOfFault += maxWSSize -init_size;
		for (int i = 0; i < numOfFault; ++i) {
			struct PageRefElement * nxt = LIST_NEXT((checker));
			struct WorkingSetElement * faulted_Elem =
					(struct WorkingSetElement *) kmalloc(
							sizeof(struct WorkingSetElement));
			faulted_Elem->virtual_address = checker->virtual_address;
			if (!checker){
				numOfFault=i;
			            break;
			}
			LIST_INSERT_TAIL(&temp_WS, faulted_Elem);
			LIST_REMOVE(&(temp_ref), checker);
			checker = nxt;
		}
	}
	// init array
	struct VictimData data[maxWSSize];
	struct WorkingSetElement * First_Elem=LIST_FIRST(&temp_WS);

	//struct PageRefElement * nxt =LIST_NEXT(&(checker));
	for(int i=0;i<maxWSSize;++i){
		struct WorkingSetElement * nxt_Elem =LIST_NEXT(First_Elem);
		data[i].va =First_Elem->virtual_address;
		data[i].FAppearance= 0;
		First_Elem =nxt_Elem;
	}
	struct PageRefElement * loop_ref;
	LIST_FOREACH(loop_ref,&(temp_ref)){ // to trace all ref
		struct PageRefElement * nxt =LIST_NEXT((loop_ref));
		struct WorkingSetElement * loop_WS;
		int inActiveWS=0;
		LIST_FOREACH(loop_WS,&(temp_WS)){ // to check if exist in ws
			if(loop_WS->virtual_address==loop_ref->virtual_address){
				inActiveWS=1;
				break;
			}
		}
		if(inActiveWS==1)
			continue;
		int farthestIndex=-1;
		int maxAppearance=-1;
		for(int i=0;i<maxWSSize;++i){// found victim
			int indxAfterFault=0;
			data[i].FAppearance=-1;
			while(nxt!=NULL){  // calc first appear for each element
				indxAfterFault++;
				struct PageRefElement * innet_nxt=LIST_NEXT((nxt));
				if(data[i].va==nxt->virtual_address){
					data[i].FAppearance=indxAfterFault;
					if(maxAppearance<data[i].FAppearance){
						farthestIndex=i;
						maxAppearance=indxAfterFault;
					}
					break;
				}

				nxt =innet_nxt;
			}
			nxt =LIST_NEXT((loop_ref));
		}
		struct WorkingSetElement *remove_elem;
		LIST_FOREACH(loop_WS,&(temp_WS)){
			if(loop_WS->virtual_address==data[farthestIndex].va){
				remove_elem=loop_WS;
				data[farthestIndex].va = loop_ref->virtual_address;
				data[farthestIndex].FAppearance= -1;
				struct WorkingSetElement * enter_item= (struct WorkingSetElement *) kmalloc(sizeof(struct WorkingSetElement));
				enter_item->virtual_address =loop_ref->virtual_address;
				LIST_INSERT_HEAD(&(temp_WS),enter_item);
				numOfFault++;
				// to new clearly search
				farthestIndex = -1;
				maxAppearance = -1;
				break;
			}
		}/**/

		LIST_REMOVE(&(temp_WS),remove_elem);

	}
	delete_WS_and_Ref(&temp_WS,&temp_ref);
	return numOfFault;

	//Comment the following line
	panic("get_optimal_num_faults() is not implemented yet...!!");
}

void page_fault_handler(struct Env * faulted_env, uint32 fault_va) {
#if USE_KHEAP
	if (isPageReplacmentAlgorithmOPTIMAL()) {
		//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #1 Optimal Reference Stream
		//Your code is here

		/*
		 * 4 cases
		 * # 	!isExist & !maxSize -> go to 11
		 * #	isExist & !maxSize -> skip
		 * #	!isExist & maxSize -> go to 22
		 * #	isExist & maxSize  -> skip
		 *
		 *
		 * */
		//1
		if (LIST_EMPTY(&faulted_env->temp_WS_list)) {
		    struct WorkingSetElement *orig;
		    LIST_FOREACH(orig, &faulted_env->page_WS_list) {

		        struct WorkingSetElement *shadow =
		            (struct WorkingSetElement*) kmalloc(sizeof(struct WorkingSetElement));

		        shadow->virtual_address = orig->virtual_address;
		        shadow->sweeps_counter = 0;

		        LIST_INSERT_TAIL(&faulted_env->temp_WS_list, shadow);
		    }
		cprintf("[1] temp_WS_list size after init: %d\n", LIST_SIZE(&faulted_env->temp_WS_list));
		}
		fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);
		cprintf("\n==== FAULT on VA = %x ====\n", fault_va);


		uint32 perm = PERM_PRESENT | PERM_WRITEABLE|PERM_USER;

		//2
		uint32 *ptr = NULL;
	//	get_page_table(faulted_env->env_page_directory, fault_va, &ptr);
		struct FrameInfo * frame = get_frame_info(faulted_env->env_page_directory,fault_va,&ptr);

		if (frame == NULL) {
			cprintf("[2] Page table NOT FOUND for VA = %x\n", fault_va);
			if (allocate_frame(&frame) != 0)
				panic("no frame AValiable");//ahm 7aga tt2kd ink bt5d nos5a

			if (map_frame(faulted_env->env_page_directory, frame, fault_va,
					perm) != 0)
				panic("map not complete");
		} else {
			//inline void pt_set_page_permissions(uint32* directory, uint32 virtual_address, uint32 permissions_to_set, uint32 permissions_to_clear)
		    cprintf("[2] Page table FOUND, SET PRESENT for %x\n", fault_va);

			pt_set_page_permissions(faulted_env->env_page_directory, fault_va,
					PERM_PRESENT, 0);		// to set present =1
		}

		//3
		struct WorkingSetElement *myElem;
		int isExist = 0;		//0 ->false
		LIST_FOREACH(myElem,&faulted_env->temp_WS_list)
		{
			if (myElem->virtual_address == fault_va) {
				isExist = 1;
				break;
			}
		}

		uint32 curSize = LIST_SIZE(&faulted_env->temp_WS_list);
		if (isExist == 1) {
		    cprintf("[3] Page already in Active WS -> SKIP\n");

//skip

		} else {
			if (curSize == faulted_env->page_WS_max_size) {
				myElem = LIST_FIRST(&(faulted_env->temp_WS_list));
				while (myElem != NULL) {
					struct WorkingSetElement *nextElem = LIST_NEXT(myElem);
					pt_set_page_permissions(faulted_env->env_page_directory,myElem->virtual_address, 0, PERM_PRESENT); // to clear present
					cprintf("   - Remove VA = %x from Active WS\n", myElem->virtual_address);
					LIST_REMOVE(&faulted_env->temp_WS_list, myElem);
					kfree((void*)myElem);
					myElem = nextElem;
				}
				 cprintf("[3] WS FULL → RESET pages + DELETE all entries\n");
			}else
			    cprintf("[3] Page NOT in WS AND WS not full > INSERT\n");

			//4
			myElem = (struct WorkingSetElement*) kmalloc(
					sizeof(struct WorkingSetElement));
			myElem->virtual_address = fault_va;
			myElem->sweeps_counter = 0;
			LIST_INSERT_TAIL(&faulted_env->temp_WS_list, myElem);
			cprintf("[4] Added VA = %x to Active WS (newElem)\n", fault_va);

		}



		//5

		struct PageRefElement * curRef = (struct PageRefElement *) kmalloc(
				sizeof(struct PageRefElement));
		curRef->virtual_address = fault_va;
		LIST_INSERT_TAIL(&faulted_env->referenceStreamList, curRef);
		cprintf("[5] Added VA = %x to Reference Stream\n", fault_va);


		/**
		 *
		 *
		 *
		 *
		 *
		 *
		 *
		 *
		 * end
		 *
		 *
		 *
		 * */

		//Comment the following line
		//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
	} else {
		struct WorkingSetElement *victimWSElement = NULL;
		uint32 wsSize = LIST_SIZE(&(faulted_env->page_WS_list));
		if (wsSize < (faulted_env->page_WS_max_size)) {
			//TODO: [PROJECT'25.GM#3] FAULT HANDLER I - #3 placement
			//Your code is here
			uint32 new_fault_va = ROUNDDOWN(fault_va, PAGE_SIZE);

			struct FrameInfo *new_frame_ptr;
			int frame_alloc = allocate_frame(&new_frame_ptr);
			if (frame_alloc != 0) {
				panic("failed to allocate frame");
			}

			map_frame(faulted_env->env_page_directory, new_frame_ptr,
					new_fault_va,
					PERM_PRESENT | PERM_USER | PERM_WRITEABLE|PERM_USED);//PERM_USED-> for clock algo

			int page_env = pf_read_env_page(faulted_env, (void*) new_fault_va);

			if (page_env == E_PAGE_NOT_EXIST_IN_PF) {
				// Check if it's stack or heap
				if (!((new_fault_va >= USTACKBOTTOM && new_fault_va < USTACKTOP)
						|| (new_fault_va >= USER_HEAP_START
								&& new_fault_va < USER_HEAP_MAX))) {
					env_exit();
				}
			}

			struct WorkingSetElement *comming_element =
					env_page_ws_list_create_element(faulted_env, new_fault_va);

			if (faulted_env->page_last_WS_element == NULL) {
				LIST_INSERT_TAIL(&(faulted_env->page_WS_list), comming_element);
				if (LIST_SIZE(&(faulted_env->page_WS_list))
						== faulted_env->page_WS_max_size) {
					faulted_env->page_last_WS_element = LIST_FIRST(
							&(faulted_env->page_WS_list));
					/**/
				}
			} else {
				LIST_INSERT_BEFORE(&(faulted_env->page_WS_list),
						faulted_env->page_last_WS_element, comming_element);
			}
			//Comment the following line
			//panic("page_fault_handler().PLACEMENT is not implemented yet...!!");
		} else {
			if (isPageReplacmentAlgorithmCLOCK()) {
				//TODO: [PROJECT'25.IM#1] FAULT HANDLER II - #3 Clock Replacement
				//Your code is here

				struct WorkingSetElement *cur =
						faulted_env->page_last_WS_element;
				if (cur == NULL)
					cur = LIST_FIRST(&(faulted_env->page_WS_list));

				while (1) {
					uint32 va = cur->virtual_address;
					int perms = pt_get_page_permissions(
							faulted_env->env_page_directory, va);

					if (perms == -1) {
						// should not happen for a valid WS entry, but safe-guard
						cur = cur->prev_next_info.le_next;
						if (!cur)
							cur = LIST_FIRST(&(faulted_env->page_WS_list));
						continue;
					}

					if (perms & PERM_USED) {
						// give second chance: clear used bit and advance
						pt_set_page_permissions(faulted_env->env_page_directory,
								va, 0, PERM_USED);
						cur = cur->prev_next_info.le_next;
						if (!cur)
							cur = LIST_FIRST(&(faulted_env->page_WS_list));
						continue;
					}

					/* ===== victim found (USED == 0) ===== */

					// get victim frame info
					uint32 *ptr_table = NULL;
					struct FrameInfo *victim_frame = get_frame_info(
							faulted_env->env_page_directory, va, &ptr_table);
					uint32 victim_perms = pt_get_page_permissions(
							faulted_env->env_page_directory, va);

					// if modified, write back
					if (victim_perms & PERM_MODIFIED) {
						pf_update_env_page(faulted_env, va, victim_frame);
					}

					// unmap victim
					unmap_frame(faulted_env->env_page_directory, va);

					// allocate a NEW frame for the fault_va
					struct FrameInfo *new_frame = NULL;
					if (allocate_frame(&new_frame) != E_NO_MEM) {
						// map new frame to fault_va
						map_frame(faulted_env->env_page_directory, new_frame,
								fault_va, PERM_USER | PERM_WRITEABLE|PERM_USED);

						// read page content from page file (or create if stack/heap)
						int r = pf_read_env_page(faulted_env, (void*) fault_va);
						if (r == E_PAGE_NOT_EXIST_IN_PF) {
							if (!((fault_va >= USER_HEAP_START
									&& fault_va < USER_HEAP_MAX)
									|| (fault_va >= USTACKBOTTOM
											&& fault_va < USTACKTOP))) {
								// invalid access: undo mapping and kill env
								unmap_frame(faulted_env->env_page_directory,
										fault_va);
								cprintf(
										"Accessing an address outside user heap and stack\n");
								env_exit();
							}
							// else leave zero page (stack/heap new page)
						}

						// now update WS element atomically (after successful map/read)
						cur->virtual_address = fault_va;
						cur->sweeps_counter = 0;

						// link the new frame back to the ws element
						new_frame->myWS = cur;

						// advance page_last_WS_element to the next element after the victim
						struct WorkingSetElement *next =
								cur->prev_next_info.le_next;
						if (next == NULL)
							next = LIST_FIRST(&(faulted_env->page_WS_list));
						faulted_env->page_last_WS_element = next;

						break; // done replacement
					} else {
						// allocation failed: this is severe; you can panic or try next victim (but most kernels panic)
						panic(
								"page_fault_handler: allocate_frame() returned E_NO_MEM in CLOCK replacement");
					}

					//Comment the following line
					//panic("page_fault_handler().REPLACEMENT is not implemented yet...!!");
				}
			}
		}
	}

#endif
}

void __page_fault_handler_with_buffering(struct Env * curenv, uint32 fault_va) {
	panic("this function is not required...!!");
}

