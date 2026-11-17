#pragma once

enum process_state {
    PROC_WAITING,
    PROC_RUNNING,
    PROC_FINISHED,
};

struct process {
   int pid;
   int priority;
   int execution_time;
   enum process_state state;
};
