This project is a simulation of a mini kernel shows how a few core OS pieces fit together:
- a process scheduler using sjf fcfs priority and round robin algorithms

- a memory management system using paging, physical and virtual address translation ,  FIFO / LRU / Optimal , TLB and EAT

- all that usable thought a simple user interface

  ## Project layout
 
```
.
├── Makefile
├── inc/
│   ├── cpu.h            
│   ├── cpu_internal.h  
│   ├── kernel.h        
│   ├── scheduler.h      
│   └── user.h           
└── src/
    ├── main.c           
    ├── cpu.c            
    ├── kernel.c         
    ├── scheduler.c      
    └── user.c           
```
 
## Build and run

```
make
./bin/ZAAY
```
