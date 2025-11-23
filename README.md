# EDF_DPM (Earliest Deadline First with Dynamic Procrastination Management)

This project implements an EDF (Earliest Deadline First) scheduler enhanced with Dynamic Procrastination Management (DPM) to optimize CPU idle times.

---

## Requirements
1. g++ Compiler
2. Linux or Windows (with a Bash terminal recommended)
3. tasks.txt formatted properly (as shown in the output)


## Compilation and Execution

### Step 1: Compile the Program

```bash
g++ main.c -o main
```

### Step 2: Run the Program

```bash
./main tasks.txt
```

### Output

```bash
--- Task Set ---
ID      Arrival Period  WCET    Deadline
------------------------------------------
0       0       5       1       5
1       0       15      2       15
2       0       30      3       30
------------------------------------------
Task Set Utilization: 0.433 (43.3%)
Schedulability Check: Task set *might* be schedulable under EDF (Utilization <= 1).
Calculated Hyperperiod: 30

--- Running Procrastination (DPS) ---
Threshold for potential shutdown: 0
Time | Event
-----|----------------------------------------------------------------------
0    | Job T0_J0 released (D: 5, LST: 4)
0    | Job T1_J0 released (D: 15, LST: 13)
0    | Job T2_J0 released (D: 30, LST: 27)
0    | Starting Job T0_J0 (LST 4) [CPU was idle]
1    | Finished Job T0_J0
1    | Starting Job T1_J0 (LST 13) [CPU was idle]
3    | Finished Job T1_J0
3    | Starting Job T2_J0 (LST 27) [CPU was idle]
5    | Job T0_J1 released (D: 10, LST: 9)
5    | Preempting Job T2_J0 by T0_J1
5    | Starting Job T0_J1 ...
6    | Finished Job T0_J1
6    | Starting Job T2_J0 (LST 27) [CPU was idle]
7    | Finished Job T2_J0
7    | Ready queue empty for first time. DPS rules will apply on next idle.
7    | Entering DPS Procrastination Mode (LST gating active when idle).
7    | DPS: Initial idle period (3 >= 0) eligible for shutdown.
7    | DPS Mode: Still Idle, Ready Queue Empty. Waiting for arrival.
10   | Job T0_J2 released (D: 15, LST: 14)
10   | DPS Gating: Holding Job T0_J2 (LST: 14 > Current: 10)
14   | DPS: Starting job. Exiting Procrastination Mode.
14   | Starting Job T0_J2 (LST 14) [CPU was idle]
15   | Finished Job T0_J2
15   | Entering DPS Procrastination Mode (LST gating active when idle).
15   | DPS: Initial idle period (0 >= 0) eligible for shutdown.
15   | Job T0_J3 released (D: 20, LST: 19)
15   | Job T1_J1 released (D: 30, LST: 28)
15   | DPS Gating: Holding Job T0_J3 (LST: 19 > Current: 15)
19   | DPS: Starting job. Exiting Procrastination Mode.
19   | Starting Job T0_J3 (LST 19) [CPU was idle]
20   | Finished Job T0_J3
20   | Job T0_J4 released (D: 25, LST: 24)
20   | Starting Job T0_J4 (LST 24) [CPU was idle]
21   | Finished Job T0_J4
21   | Starting Job T1_J1 (LST 28) [CPU was idle]
23   | Finished Job T1_J1
23   | Entering DPS Procrastination Mode (LST gating active when idle).
23   | DPS: Initial idle period (2 >= 0) eligible for shutdown.
23   | DPS Mode: Still Idle, Ready Queue Empty. Waiting for arrival.
25   | Job T0_J5 released (D: 30, LST: 29)
25   | DPS Gating: Holding Job T0_J5 (LST: 29 > Current: 25)
29   | DPS: Starting job. Exiting Procrastination Mode.
29   | Starting Job T0_J5 (LST 29) [CPU was idle]
30   | Finished Job T0_J5
30   | Entering DPS Procrastination Mode (LST gating active when idle).
30   | DPS: Initial idle period (0 >= 0) eligible for shutdown.
30   | Job T0_J6 released (D: 35, LST: 34)
30   | Job T1_J2 released (D: 45, LST: 43)
30   | Job T2_J1 released (D: 60, LST: 57)
30   | DPS Gating: Holding Job T0_J6 (LST: 34 > Current: 30)
-----|----------------------------------------------------------------------
--- Hyperperiod (30) Reached ---
Total Busy Time: 13 units
Total Idle Time: 17 units
Idle time while DPS LST Gating Active: 17 units
Number of Idle Periods Eligible for Shutdown (>= 0): 4
CPU Utilization (Simulated): 43.33%
Context Switches (Preemptions): 1
Deadlines Missed: 0
Cleaned up 3 unfinished jobs from ready queue.

--- Simulation Summary ---
Result: Task set is **SCHEDULABLE** for the hyperperiod.
```



