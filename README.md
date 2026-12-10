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
