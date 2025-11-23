#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define min(a,b) ((a) < (b) ? (a) : (b))
#define max(a,b) ((a) > (b) ? (a) : (b))

#define SHUTDOWN_THRESHOLD 0 // for the sake of this assignment

typedef struct { /* ... Task struct ... */
    int id; int arrival; int period; int WCET; int deadline; int instances_created;
} Task;

typedef struct JobNode { /* ... JobNode struct ... */
    int task_id; int job_id; int arrival; int execution; int execution_left; int abs_deadline;
    int latest_start_time; // <-- Added LST
    struct JobNode* next;
} JobNode;

typedef struct { /* ... ReleaseArrayElement ... */
    int task_id; int release_time;
} ReleaseArrayElement;

// --- Global Variables ---
JobNode* ready_queue_head = NULL;
int ready_queue_size = 0;
int dps_ever_activated = 0;
int dps_procrastination_active = 0; 

// gcd (Greatest Common Divisor)
int gcd(int a, int b) { while (b != 0) { int temp = b; b = a % b; a = temp; } return a; }
// lcm (Least Common Multiple)
int lcm(int a, int b) { if (a == 0 || b == 0) return 0; long long res = ((long long)a / gcd(a, b)) * b; if (res > INT_MAX) { fprintf(stderr, "Warning: Hyperperiod overflow...\n"); return INT_MAX; } return (int)res; }
// read_taskset
void read_taskset(char *filename, Task **tasks, int *n) { /* ... Full function ... */ FILE *fin = fopen(filename, "r"); if (!fin) { perror("Error opening taskset file"); exit(EXIT_FAILURE); } if (fscanf(fin, "%d", n) != 1) { fprintf(stderr, "Error reading number of tasks...\n"); fclose(fin); exit(EXIT_FAILURE); } if (*n <= 0) { fprintf(stderr, "Number of tasks must be positive...\n"); fclose(fin); exit(EXIT_FAILURE); } *tasks = (Task*)malloc((*n) * sizeof(Task)); if (!(*tasks)) { perror("Error allocating memory for tasks..."); fclose(fin); exit(EXIT_FAILURE); } for (int i = 0; i < (*n); i++) { (*tasks)[i].instances_created = 0; } for (int i = 0; i < (*n); i++) { (*tasks)[i].id = i; if (fscanf(fin, "%d %d %d %d", &(*tasks)[i].arrival, &(*tasks)[i].period, &(*tasks)[i].WCET, &(*tasks)[i].deadline) != 4) { fprintf(stderr, "Error reading data for task %d...\n", i); fclose(fin); free(*tasks); exit(EXIT_FAILURE); } if ((*tasks)[i].period <= 0 || (*tasks)[i].WCET <= 0 || (*tasks)[i].deadline <= 0) { fprintf(stderr, "Error: Task %d has non-positive params...\n", i); fclose(fin); free(*tasks); exit(EXIT_FAILURE); } /* Warnings for WCET > D or WCET > P can go here */ } fclose(fin); }
// print_taskset
void print_taskset(Task *tasks, int n) { /* ... Full function ... */ if (n > 0) { printf("--- Task Set ---\nID\tArrival\tPeriod\tWCET\tDeadline\n------------------------------------------\n"); for (int i = 0; i < n; i++) printf("%d\t%d\t%d\t%d\t%d\n", tasks[i].id, tasks[i].arrival, tasks[i].period, tasks[i].WCET, tasks[i].deadline); printf("------------------------------------------\n"); } else printf("Task set is empty.\n"); }
// calculate_utilization
double calculate_utilization(Task *tasks, int n) { /* ... Full function ... */ double util = 0.0; for (int i = 0; i < n; i++) if (tasks[i].period > 0) util += (double) tasks[i].WCET / (double) tasks[i].period; return util; }
// calculate_hyperperiod
int calculate_hyperperiod(Task *tasks, int n) { /* ... Full function ... */ if (n == 0) return 0; int hyperperiod = 1; int max_arrival = 0; int initial_period_found = 0; for(int i=0; i<n; ++i) if (tasks[i].period > 0) { hyperperiod = tasks[i].period; initial_period_found = 1; break; } if (!initial_period_found) return 0; for (int i = 0; i < n; i++) { if (tasks[i].period > 0) { hyperperiod = lcm(hyperperiod, tasks[i].period); if (hyperperiod == INT_MAX) return INT_MAX; } if (tasks[i].arrival > max_arrival) max_arrival = tasks[i].arrival; } if (hyperperiod <= 0) { fprintf(stderr, "Error: Calculated hyperperiod not positive...\n"); return 0; } return hyperperiod; }

// generate_job: Now calculates LST
JobNode* generate_job(Task *task, int current_time) {
    JobNode* new_job = (JobNode*)malloc(sizeof(JobNode));
    if (!new_job) { /* ... error handling ... */ perror("malloc failed"); exit(EXIT_FAILURE); }
    memset(new_job, 0, sizeof(JobNode));
    new_job->task_id = task->id;
    new_job->job_id = task->instances_created;
    new_job->arrival = current_time;
    new_job->execution = task->WCET;
    new_job->execution_left = task->WCET;
    new_job->abs_deadline = current_time + task->deadline;
    // Calculate Latest Start Time
    new_job->latest_start_time = new_job->abs_deadline - new_job->execution;
    // Ensure LST is not before arrival (can happen if WCET > Deadline)
    new_job->latest_start_time = max(new_job->latest_start_time, new_job->arrival);
    new_job->next = NULL;
    task->instances_created += 1;
    return new_job;
}

// push_job_to_ready_queue: (Same as before - EDF sort)
void push_job_to_ready_queue(JobNode* new_job) { /* ... Same EDF sort ... */
    if (ready_queue_head == NULL || new_job->abs_deadline < ready_queue_head->abs_deadline || (new_job->abs_deadline == ready_queue_head->abs_deadline && new_job->task_id < ready_queue_head->task_id) ) { new_job->next = ready_queue_head; ready_queue_head = new_job; }
    else { JobNode* current = ready_queue_head; while (current->next != NULL && (current->next->abs_deadline < new_job->abs_deadline || (current->next->abs_deadline == new_job->abs_deadline && current->next->task_id < new_job->task_id)) ) { current = current->next; } new_job->next = current->next; current->next = new_job; }
    ready_queue_size++;
}

// pop_job_from_ready_queue: (Same as before)
JobNode* pop_job_from_ready_queue() { /* ... Same pop ... */ if (ready_queue_head == NULL) { return NULL; } JobNode* popped_job = ready_queue_head; ready_queue_head = ready_queue_head->next; popped_job->next = NULL; ready_queue_size--; return popped_job; }
// peek_ready_queue_head: (Same as before)
JobNode* peek_ready_queue_head() { /* ... Same peek ... */ return ready_queue_head; }
// find_next_arrival_time: (Same as before)
int find_next_arrival_time(int current_time, int n, ReleaseArrayElement* release_array, int hyperperiod) { /* ... Same find ... */ int next_arrival = INT_MAX; for (int i = 0; i < n; i++) { if (release_array[i].release_time >= current_time && release_array[i].release_time < hyperperiod) { next_arrival = min(next_arrival, release_array[i].release_time); } } return (next_arrival == INT_MAX) ? hyperperiod : next_arrival; }

// --- EDF-DPS Scheduler (LST-based starts during procrastination) ---
int run_scheduler(Task* tasks, int n, int hyperperiod) {
    int current_time = 0;
    int busy_time = 0;
    int idle_time = 0;
    int dps_procrastination_idle_time = 0; // Idle time while DPS LST gating is active
    int dps_shutdown_eligible_periods = 0; // Count periods identified as long enough for shutdown
    int context_switches = 0;
    int deadlines_missed = 0;

    // Reset global state
    ready_queue_head = NULL;
    ready_queue_size = 0;
    dps_ever_activated = 0;
    dps_procrastination_active = 0;


    ReleaseArrayElement *release_array = (ReleaseArrayElement *)malloc(n * sizeof(ReleaseArrayElement));
    if (!release_array) { /* .ReleaseArrayElement *.. error handling ... */ perror("malloc failed"); exit(EXIT_FAILURE); }
    for (int i = 0; i < n; i++) { /* ... init release array ... */
        release_array[i].task_id = tasks[i].id;
        release_array[i].release_time = tasks[i].arrival;
        tasks[i].instances_created = 0;
    }

    printf("\n--- Running Procrastination (DPS) ---\n");
    printf("Threshold for potential shutdown: %d\n", SHUTDOWN_THRESHOLD);
    printf("Time | Event\n");
    printf("-----|----------------------------------------------------------------------\n");

    JobNode* running_job = NULL;

    while (current_time < hyperperiod) {
        
        int next_event_time = hyperperiod;
        
        int next_arrival = find_next_arrival_time(current_time, n, release_array, hyperperiod);
        next_event_time = min(next_event_time, next_arrival);

        if (running_job != NULL) {
            int completion_time = current_time + running_job->execution_left;
            next_event_time = min(next_event_time, completion_time);
        }
        else if (dps_procrastination_active) { // CPU is idle and DPS LST gating is on
            JobNode* head_job = peek_ready_queue_head();
            if (head_job != NULL && current_time < head_job->latest_start_time) {
                 // We are waiting for the LST of the head job
                 next_event_time = min(next_event_time, head_job->latest_start_time);
            }
            // If ready queue is empty while procrastinating, next event is just arrival (handled by 1a)
        }

        // Stall prevention (same as before)
        if (next_event_time <= current_time && (running_job != NULL || peek_ready_queue_head() != NULL || next_arrival == current_time)) { /* Allow loop */ }
        else if (next_event_time <= current_time) { next_event_time = max(current_time + 1, next_arrival); next_event_time = min(next_event_time, hyperperiod); printf("%-4d | Warning: Potential stall...\n", current_time); }


        
        int time_elapsed = next_event_time - current_time;
        if (time_elapsed < 0) { /* error */ time_elapsed = 0; }

        if (running_job != NULL) {
            if (time_elapsed > 0) { running_job->execution_left -= time_elapsed; busy_time += time_elapsed; }
        } else { // CPU is idle
            if (time_elapsed > 0) {
                idle_time += time_elapsed;
                if (dps_procrastination_active) { // Count idle time only when DPS LST gating is active
                    dps_procrastination_idle_time += time_elapsed;
                }
            }
        }
        int prev_time = current_time;
        current_time = next_event_time;


        
        // ... (Deadline checking logic is the same) ...
        if (running_job != NULL && current_time > running_job->abs_deadline) { printf("%-4d | !!! DEADLINE MISSED (RUNNING)...\n", current_time); deadlines_missed++; free(running_job); running_job = NULL; }
        JobNode* prev_ready = NULL; JobNode* curr_ready = ready_queue_head; while (curr_ready != NULL) { if (current_time > curr_ready->abs_deadline) { printf("%-4d | !!! DEADLINE MISSED (READY)...\n", current_time); deadlines_missed++; JobNode* missed_job = curr_ready; if (prev_ready == NULL) { ready_queue_head = curr_ready->next; curr_ready = ready_queue_head; } else { prev_ready->next = curr_ready->next; curr_ready = curr_ready->next; } ready_queue_size--; free(missed_job); } else { prev_ready = curr_ready; curr_ready = curr_ready->next; } }

        if (running_job != NULL && running_job->execution_left <= 0) {
            printf("%-4d | Finished Job T%d_J%d\n", current_time, running_job->task_id, running_job->job_id);
            free(running_job);
            running_job = NULL;
            // Check if ready queue is empty now to potentially activate DPS *mode*
            if (ready_queue_head == NULL) {
                 if (!dps_ever_activated) {
                     dps_ever_activated = 1; // First time activation
                     printf("%-4d | Ready queue empty for first time. DPS rules will apply on next idle.\n", current_time);
                 }
                 if(dps_ever_activated && !dps_procrastination_active) {
                    // Become idle and empty *after* initial activation, enter procrastination mode
                    dps_procrastination_active = 1;
                    printf("%-4d | Entering DPS Procrastination Mode (LST gating active when idle).\n", current_time);
                    // Check if this idle period is long enough for shutdown eligibility
                    int next_arrival_on_idle = find_next_arrival_time(current_time, n, release_array, hyperperiod);
                    if (next_arrival_on_idle - current_time >= SHUTDOWN_THRESHOLD) {
                         dps_shutdown_eligible_periods++;
                         printf("%-4d | DPS: Initial idle period (%d >= %d) eligible for shutdown.\n", current_time, next_arrival_on_idle - current_time, SHUTDOWN_THRESHOLD);
                    }
                 }
            }
        }

        int arrival_occurred = 0;
        for (int i = 0; i < n; i++) {
            if (release_array[i].release_time == current_time) {
                JobNode* generated_job_ptr = generate_job(&tasks[release_array[i].task_id], current_time);
                printf("%-4d | Job T%d_J%d released (D: %d, LST: %d)\n", // Log LST
                       current_time, generated_job_ptr->task_id, generated_job_ptr->job_id,
                       generated_job_ptr->abs_deadline, generated_job_ptr->latest_start_time);
                push_job_to_ready_queue(generated_job_ptr);
                arrival_occurred = 1;
                release_array[i].release_time += tasks[release_array[i].task_id].period;

                
               
            }
        }

        
        JobNode* highest_priority_ready = peek_ready_queue_head();

        // 4a. Preemption Check (if running)
        if (running_job != NULL) {
            // Exit procrastination mode if we start running a job
             if (dps_procrastination_active) {
                 printf("%-4d | DPS: CPU Busy. Exiting Procrastination Mode.\n", current_time);
                 dps_procrastination_active = 0;
             }

            if (highest_priority_ready != NULL &&
                (highest_priority_ready->abs_deadline < running_job->abs_deadline ||
                 (highest_priority_ready->abs_deadline == running_job->abs_deadline && highest_priority_ready->task_id < running_job->task_id)))
            {
                printf("%-4d | Preempting Job T%d_J%d by T%d_J%d\n", /* ... */ current_time, running_job->task_id, running_job->job_id, highest_priority_ready->task_id, highest_priority_ready->job_id);
                context_switches++;
                push_job_to_ready_queue(running_job);
                running_job = pop_job_from_ready_queue();
                printf("%-4d | Starting Job T%d_J%d ...\n", current_time, running_job->task_id, running_job->job_id);
            } // else: Running job continues

        } else { // running_job == NULL
            if (highest_priority_ready != NULL) {
                 // Ready queue has jobs, CPU is idle. Decide whether to start.
                 int start_job_now = 0;
                 if (dps_procrastination_active) { // Check LST only if DPS mode is on
                      if (current_time >= highest_priority_ready->latest_start_time) {
                           start_job_now = 1; // LST reached or passed
                      } else {
                           // LST not reached, remain idle and wait.
                           printf("%-4d | DPS Gating: Holding Job T%d_J%d (LST: %d > Current: %d)\n",
                                  current_time, highest_priority_ready->task_id, highest_priority_ready->job_id,
                                  highest_priority_ready->latest_start_time, current_time);
                           // Next event time calculation in Step 1 handles waiting for LST
                      }
                 } else {
                      // DPS not active (either never triggered or CPU was busy before), start immediately
                      start_job_now = 1;
                 }

                 if (start_job_now) {
                      // Exit procrastination mode as we are about to run a job
                      if (dps_procrastination_active) {
                          printf("%-4d | DPS: Starting job. Exiting Procrastination Mode.\n", current_time);
                          dps_procrastination_active = 0;
                      }
                      running_job = pop_job_from_ready_queue();
                      printf("%-4d | Starting Job T%d_J%d (LST %d) [CPU was idle]\n",
                             current_time, running_job->task_id, running_job->job_id, running_job->latest_start_time);
                 }

            } else {
                 // CPU Idle AND Ready Queue Empty
                 // This is where we potentially enter DPS procrastination mode
                 if (dps_ever_activated && !dps_procrastination_active) {
                      dps_procrastination_active = 1; // Enter the mode
                      printf("%-4d | Entering DPS Procrastination Mode (LST gating active when idle).\n", current_time);
                      // Check if this idle period is long enough for shutdown eligibility
                      int next_arrival_on_idle = find_next_arrival_time(current_time, n, release_array, hyperperiod);
                      if (next_arrival_on_idle - current_time >= SHUTDOWN_THRESHOLD) {
                           dps_shutdown_eligible_periods++;
                           printf("%-4d | DPS: Initial idle period (%d >= %d) eligible for shutdown.\n", current_time, next_arrival_on_idle - current_time, SHUTDOWN_THRESHOLD);
                      } else if (prev_time != current_time){
                           printf("%-4d | DPS: Idle period too short (%d < %d) for shutdown.\n", current_time, next_arrival_on_idle - current_time, SHUTDOWN_THRESHOLD);
                      }
                 } else if (!dps_ever_activated && prev_time != current_time) {
                      // Don't activate DPS mode yet, just note queue is empty
                      printf("%-4d | Ready queue empty. CPU Idle. (DPS not yet activated)\n", current_time);
                 }
                 // If already in dps_procrastination_active mode and queue is empty, just continue idling.
                 else if (dps_procrastination_active && prev_time != current_time) {
                       printf("%-4d | DPS Mode: Still Idle, Ready Queue Empty. Waiting for arrival.\n", current_time);
                 }
            }
        } // End idle logic

        if (current_time >= hyperperiod) break;
    } // End while loop

    // Final Summary
    printf("-----|----------------------------------------------------------------------\n");
    printf("--- Hyperperiod (%d) Reached ---\n", hyperperiod);
    // ... (rest of summary print statements, use dps_procrastination_idle_time, dps_shutdown_eligible_periods) ...
    printf("Total Busy Time: %d units\n", busy_time);
    printf("Total Idle Time: %d units\n", idle_time);
    printf("Idle time while DPS LST Gating Active: %d units\n", dps_procrastination_idle_time);
    printf("Number of Idle Periods Eligible for Shutdown (>= %d): %d\n", SHUTDOWN_THRESHOLD, dps_shutdown_eligible_periods);
    if (hyperperiod > 0) printf("CPU Utilization (Simulated): %.2f%%\n", (100.0 * busy_time) / hyperperiod);
    else printf("CPU Utilization: N/A (Hyperperiod is 0)\n");
    printf("Context Switches (Preemptions): %d\n", context_switches);
    printf("Deadlines Missed: %d\n", deadlines_missed);

    // Cleanup
    // ... (cleanup logic same as before) ...
    JobNode* temp; int cleaned_ready = 0; while (ready_queue_head != NULL) { temp = ready_queue_head; ready_queue_head = ready_queue_head->next; free(temp); cleaned_ready++; } if(cleaned_ready > 0) printf("Cleaned up %d unfinished jobs from ready queue.\n", cleaned_ready); if (running_job != NULL) { printf("Cleaned up unfinished running job T%d_J%d.\n", running_job->task_id, running_job->job_id); free(running_job); running_job = NULL; } free(release_array);

    return deadlines_missed;
}

// --- Main Function ---
int main(int argc, char *argv[]) {
    // ... (main function is the same, runs the new scheduler) ...
    if (argc != 2) { fprintf(stderr, "Usage: %s <taskset_file>\n", argv[0]); return EXIT_FAILURE; } int n = 0; Task *tasks = NULL; read_taskset(argv[1], &tasks, &n); if (n <= 0 || tasks == NULL) { fprintf(stderr, "Failed to read or invalid task set.\n"); return EXIT_FAILURE; } print_taskset(tasks, n); double util = calculate_utilization(tasks, n); printf("Task Set Utilization: %.3f (%.1f%%)\n", util, util * 100.0); if (util > 1.0) printf("Schedulability Check: Task set is **unschedulable** under EDF (Utilization > 1).\n"); else printf("Schedulability Check: Task set *might* be schedulable under EDF (Utilization <= 1).\n"); int hyperperiod = calculate_hyperperiod(tasks, n); if (hyperperiod <= 0 || hyperperiod == INT_MAX) { fprintf(stderr, "Error: Invalid hyperperiod (%d).\n", hyperperiod); free(tasks); return EXIT_FAILURE; } printf("Calculated Hyperperiod: %d\n", hyperperiod);

    int missed_count = run_scheduler(tasks, n, hyperperiod); // Run EDF-DPS with LST gating

    printf("\n--- Simulation Summary ---\n"); if (missed_count > 0) printf("Result: Task set is **UNSCHEDULABLE** (Missed %d deadline(s)).\n", missed_count); else printf("Result: Task set is **SCHEDULABLE** for the hyperperiod.\n"); free(tasks); return (missed_count > 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}