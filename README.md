This project is a simulation of a mini kernel shows how a few core OS pieces fit together:
- CPU scheduling: FCFS, SJF, Priority, and Round Robin.
- Memory management: paging, address translation, FIFO/LRU page replacement, and TLB.
- Effective Access Time (EAT) calculation.
- Optimal page replacement demonstration.
- Inode-based mini file system backed by the filesystem.disk disk-image file.

  ## Project layout
 
```
.
├── Makefile
├── src/
    ├── cpu.h            
    ├── fs.h  
    ├── memory.h        
    ├── process.h      
    └── schedular.h           
    ├── main.c           
    ├── cpu.c            
    ├── cpu.c         
    ├── fs.c      
    └── process.c  
    └── scheduler.c
```

## Build and run

```
make clean run #on the project folder
```

## Usage
you'll get greeted with this UI where you can choose from the various options below

```
Main menu
1) Full operating system simulation
2) File system (inode allocation)
3) TLB demonstration
4) Effective Access Time (EAT) demonstration
5) Paging demonstration
6) CPU scheduler demonstration
0) Exit
```
3-6 are options that test the scheduling algorithms  and memory management functions

option 1 does a full OS simulation where you choose :
- how many processes
- what scheduling algorithm to use 
- what page replacement algorithm

then it shows this interface for example

```
CPU clock: 2
scheduler : FCFS

Processes:
 ------------------------------------------------------------------------------      -------------------- 
| pid | priority | arrival (T) | alloc (T) | maccess (T) | exec (T) |  state   |    | logical | physical |
 ------------------------------------------------------------------------------      -------------------- 
|  0  |    02    |      06     |    05     |      05     |    06    | NOSTATE  |    |    03   |    -1    |
 ------------------------------------------------------------------------------      -------------------- 
|  1  |    14    |      04     |    07     |      08     |    09    | NOSTATE  |    |    02   |    -1    |
 ------------------------------------------------------------------------------      -------------------- 
|  2  |    05    |      -1     |    02     |      03     |    09    | ARRIVED  |    |    15   |    -1    |
 ------------------------------------------------------------------------------      -------------------- 
|  3  |    07    |      07     |    03     |      04     |    07    | NOSTATE  |    |    00   |    -1    |
 ------------------------------------------------------------------------------      -------------------- 

Queue: P2

FIFO | accesses: 0  TLB hits: 0  page faults: 0

Page table:                  TLB:
 -----------------------      -------------- 
| page | frame |  used  |    | page | frame |
 -----------------------      -------------- 
|   0  |  -1   | false  |    |  -1  |  -1   |
 -----------------------      -------------- 
|   1  |  -1   | false  |    |  -1  |  -1   |
 -----------------------      -------------- 
|   2  |  -1   | false  |
 ----------------------- 
|   3  |  -1   | false  |
 ----------------------- 

Press Enter to continue...
```
where pressing enter gets you through the different cycles of the cpu 

and at the end a Gantt diagrame

```
gantt chart:
| idle |  P2  |  P1  |  P0  |  P3  |
0      2     11     20     26     33
```

then option 2 is the file system with functions like creating , writing , reading , listing and deleting files

using this easy to use interface

```
=== Mini File System (Inodes) ===
Disk: filesystem.disk (32 blocks of 64 bytes)
1) Create file  2) Write  3) Read  4) List  5) Delete  0) Back
```

