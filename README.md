# FOS - FCIS Operating System (2025 Edition)


This coursework fork contains a 32-bit x86 teaching kernel from a team project at Ain Shams University. To follow an allocation across the user/kernel boundary, start with the three changes below.

## My contributions

I worked on heap memory management in this team operating systems project at Ain Shams University. The kernel heap serves allocations inside the OS, while the user heap supports programs running on it. These changes show where I worked on each side of that boundary.

| Area | Change to inspect |
| --- | --- |
| Kernel heap | [My changes to the kernel heap implementation](https://github.com/ahmed-hesham5/FOS_PROJECT_2025_TEMPLATE/commit/db2cf45755a887606151e67f512a9d581db70f01) |
| Shared memory | [Locking changes in the kernel heap and shared memory manager](https://github.com/ahmed-hesham5/FOS_PROJECT_2025_TEMPLATE/commit/8ded83de85510477d1d518189e50548189967641) |
| User heap | [A small follow-up in the user-space heap library](https://github.com/ahmed-hesham5/FOS_PROJECT_2025_TEMPLATE/commit/29f28afa5b00245ffdb4b0bea32e212657137526) |

[Team repository](https://github.com/ahmed-hesham5/FOS_PROJECT_2025_TEMPLATE) · [My commit history](https://github.com/ahmed-hesham5/FOS_PROJECT_2025_TEMPLATE/commits/master/?author=Marwansobhy1911)


<div align="center">

![FOS](https://img.shields.io/badge/FOS-Operating%20System-blue?style=for-the-badge)
![Architecture](https://img.shields.io/badge/Architecture-x86%20(32--bit)-green?style=for-the-badge)

**An Educational Operating System Kernel for Learning OS Concepts**

</div>

---

## 📋 Table of Contents

- [Overview](#-overview)
- [Features](#-features)
- [Project Structure](#-project-structure)
- [Memory Layout](#️-memory-layout)
- [Key Configuration](#-key-configuration)
- [Learning Objectives](#-learning-objectives)
- [Contributors](#-contributors)

---

## 🎯 Overview

FOS (FCIS Operating System) is an educational operating system kernel designed for teaching operating system concepts at the Faculty of Computers and Information Science (FCIS) and provides hands-on experience with:

- Memory management and virtual memory
- Process management and scheduling
- Interrupt handling and system calls
- Concurrency and synchronization primitives
- Page replacement algorithms

The OS runs on the **i386 (x86 32-bit)** architecture and is designed to be run in the **Bochs emulator**.

---

## ✨ Features

### Memory Management
- **Boot Memory Manager**: Initial memory setup during kernel boot
- **Virtual Memory**: Full paging support with page tables
- **Kernel Heap (KHEAP)**: Dynamic memory allocation for kernel space
- **User Heap**: Dynamic memory allocation for user programs (`malloc`/`free`)
- **Shared Memory**: Inter-process memory sharing capabilities
- **Working Set Manager**: Page working set management for processes

### Page Replacement Algorithms
- **FIFO** (First In First Out)
- **Clock Algorithm**
- **Modified Clock Algorithm**
- **Optimal Algorithm** (with future reference tracking)

### Process Management
- **User Environments**: Process creation and management
- **Priority Manager**: Process priority handling
- **Context Switching**: Efficient process switching mechanism

### CPU Scheduling
- **Round Robin (RR)**: Basic time-sharing scheduler
- **Priority Round Robin (PRIRR)**: Priority-based round robin with starvation prevention

The [scheduler source](kern/cpu/sched.c) also contains MLFQ and BSD entry points. Their initialization and selection functions stop with an unimplemented marker.

### Concurrency & Synchronization
- **Semaphores**: Kernel-level semaphores (`ksemaphore`)
- **Spin Locks**: Low-level synchronization primitives
- **Sleep Locks**: Blocking locks for longer critical sections
- **Channels**: Inter-process communication mechanism

### Trap & Interrupt Handling
- **Programmable Interrupt Controller (PIC)**: Hardware interrupt management
- **Fault Handler**: Page fault and exception handling
- **System Calls**: User-to-kernel interface
- **Hardware Timer (Clock)**: Time-slicing for preemptive scheduling

### I/O & Storage
- **IDE Disk Driver**: Hard disk I/O operations
- **Page File Manager**: Swap space management for virtual memory

---

## 📁 Project Structure

```
FOS_PROJECT_2025_TEMPLATE/
├── boot/                   # Bootloader code
│   ├── boot.S             # Assembly bootloader
│   ├── main.c             # Boot main function
│   └── Makefrag           # Makefile fragment
├── inc/                    # Header files (shared between kernel and user)
│   ├── memlayout.h        # Memory layout definitions
│   ├── mmu.h              # Memory Management Unit definitions
│   ├── types.h            # Type definitions
│   ├── syscall.h          # System call definitions
│   └── ...
├── kern/                   # Kernel source code
│   ├── cmd/               # Command prompt and commands
│   ├── conc/              # Concurrency primitives
│   │   ├── channel.c      # Channel IPC
│   │   ├── ksemaphore.c   # Kernel semaphores
│   │   ├── sleeplock.c    # Sleep locks
│   │   └── kspinlock.c    # Spin locks
│   ├── cons/              # Console driver
│   ├── cpu/               # CPU and scheduling
│   │   ├── sched.c        # Scheduler implementations
│   │   ├── context_switch.S
│   │   ├── kclock.c       # Kernel clock/timer
│   │   └── picirq.c       # Interrupt controller
│   ├── disk/              # Disk I/O
│   ├── mem/               # Memory management
│   │   ├── boot_memory_manager.c
│   │   ├── memory_manager.c
│   │   ├── kheap.c        # Kernel heap
│   │   ├── shared_memory_manager.c
│   │   └── working_set_manager.c
│   ├── proc/              # Process management
│   │   ├── user_environment.c
│   │   └── priority_manager.c
│   ├── trap/              # Trap and fault handling
│   │   ├── trap.c
│   │   ├── fault_handler.c
│   │   └── syscall.c
│   ├── tests/             # Kernel test code
│   └── init.c             # Kernel initialization
├── lib/                    # Library code (shared)
├── user/                   # User programs and tests
│   ├── tst_*.c            # Test programs
│   ├── fos_*.c            # FOS sample programs
│   └── user.ld            # User program linker script
├── conf/                   # Configuration files
├── GNUmakefile            # Main makefile
├── .bochsrc               # Bochs configuration
└── grade.sh               # Grading script
```

---

## 🗺️ Memory Layout

```
Virtual Address Space (4 GB)
┌─────────────────────────────────────┐ 0xFFFFFFFF
│         Invalid Memory              │ PAGE_SIZE
├─────────────────────────────────────┤ KERNEL_HEAP_MAX
│                                     │
│         Kernel Heap (KHEAP)         │ RW/--
│                                     │
├─────────────────────────────────────┤ 0xF6000000 (KERNEL_HEAP_START)
│                                     │
│     Remapped Physical Memory        │ RW/--
│                                     │
├─────────────────────────────────────┤ 0xF0000000 (KERNEL_BASE)
│  Current Page Table (Kernel RW)     │ PTSIZE
├─────────────────────────────────────┤ VPT / KERN_STACK_TOP
│  Scheduler Kernel Stacks (per CPU)  │
├─────────────────────────────────────┤ USER_LIMIT (0xEF800000)
│  Current Page Table (User R-)       │
├─────────────────────────────────────┤ UVPT (0xEF400000)
│         Free Space                  │
├─────────────────────────────────────┤ 0xEF000000
│      Read-Only Environments         │
├─────────────────────────────────────┤ USER_TOP/UENVS (0xEEC00000)
│     User Exception Stack            │ PAGE_SIZE
├─────────────────────────────────────┤ 0xEEBFF000
│        Invalid Memory               │
├─────────────────────────────────────┤ USTACKTOP (0xEEBFE000)
│      Normal User Stack              │
│              ...                    │
├─────────────────────────────────────┤ USTACKBOTTOM
│   User Pages Working Set (Read)     │
├─────────────────────────────────────┤ USER_HEAP_MAX (0xA0000000)
│                                     │
│           User Heap                 │
│                                     │
├─────────────────────────────────────┤ USER_HEAP_START (0x80000000)
│                                     │
│      Program Code & Data            │
│                                     │
├─────────────────────────────────────┤ UTEXT (0x00800000)
│         Empty Memory                │
├─────────────────────────────────────┤ 0x00400000
│     User STAB Data (optional)       │
├─────────────────────────────────────┤ 0x00200000
│         Empty Memory                │
└─────────────────────────────────────┘ 0x00000000
```

---

## 📝 Key Configuration

### Kernel Heap
- Start: `0xF6000000`
- Max: `0xFFFFF000`

### User Heap
- Start: `0x80000000`
- Max: `0xA0000000`

### Kernel Stack Size
- 8 pages per CPU

### Page Size
- 4 KB (4096 bytes)

---

## 📚 Learning Objectives

This project is designed to teach:

1. **Memory Virtualization**
   - Page tables and address translation
   - Demand paging and page faults
   - Page replacement algorithms

2. **Process Management**
   - Process creation and termination
   - Context switching mechanisms
   - CPU scheduling algorithms

3. **Concurrency**
   - Synchronization primitives
   - Race conditions and critical sections
   - Deadlock prevention

4. **System Programming**
   - System call implementation
   - Interrupt and exception handling
   - Low-level hardware interaction

---

## 👥 Contributors

| Name | Role | LinkedIn |
|------|------|------|
| [**Ahmed Hesham Ahmed**](https://github.com/AhmedHE50) | Collaborator | [LinkedIn](https://www.linkedin.com/in/ahmed-hesham-17a9a5317?lipi=urn%3Ali%3Apage%3Ad_flagship3_profile_view_base_contact_details%3BkbOXWboWQgK03MWURUNMYA%3D%3D) |
| [**Youssef El-Sayed**](https://github.com/YoussefS14) | Collaborator | [LinkedIn](https://www.linkedin.com/in/youssefelsayed14?lipi=urn%3Ali%3Apage%3Ad_flagship3_profile_view_base_contact_details%3B%2BR9csE8zSZWZURthB3gv7g%3D%3D) |
| [**Ahmed Hesham Mohamed**](https://github.com/LowkeyAhmed) | Collaborator | [LinkedIn](https://www.linkedin.com/in/ahmed-hesham-964b782b3?lipi=urn%3Ali%3Apage%3Ad_flagship3_profile_view_base_contact_details%3B6%2Bo7%2BBDQRNGc2aMg5b%2Fqlw%3D%3D) |
| [**Marwan Sobhy**](https://github.com/Marwansobhy1911) | Collaborator | [LinkedIn](https://www.linkedin.com/in/marwan-sobhy-502430371?lipi=urn%3Ali%3Apage%3Ad_flagship3_profile_view_base_contact_details%3BSrU4y4vvRIiRiN7ddKcZog%3D%3D) |
| [**Omar Ahmed**](https://github.com/OmarElnagmy-0) | Collaborator | [LinkedIn](https://www.linkedin.com/in/omarelnagmy?lipi=urn%3Ali%3Apage%3Ad_flagship3_profile_view_base_contact_details%3BOrfFyt30Q36Zm8N8S0%2BHpQ%3D%3D) |

---

<div align="center">

**FCIS says HELLO! 👋**

*Happy Learning!*

</div>
