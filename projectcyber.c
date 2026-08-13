#include <stdio.h>
#include <string.h>

#define MAX_PROC 10

typedef struct {
    int pid;
    char type[20];
    int arrival_time;
    int burst_time;
    int priority;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int response_time;
    int is_completed;
} Process;

// --- Flush leftover input from stdin ---
void flush_input() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// --- Reset all per-run fields before each algorithm ---
void reset_processes(Process original[], Process p[], int n) {
    for (int i = 0; i < n; i++) {
        p[i] = original[i];
        p[i].is_completed = 0;
        p[i].response_time = -1;
        p[i].completion_time = 0;
        p[i].turnaround_time = 0;
        p[i].waiting_time = 0;
    }
}

// --- FCFS: sort by arrival, run in order ---
void schedule_fcfs(Process p[], int n) {
    // Sort by arrival time
    for (int i = 0; i < n - 1; i++)
        for (int j = i + 1; j < n; j++)
            if (p[j].arrival_time < p[i].arrival_time) {
                Process tmp = p[i]; p[i] = p[j]; p[j] = tmp;
            }

    int current_time = 0;
    for (int i = 0; i < n; i++) {
        if (current_time < p[i].arrival_time)
            current_time = p[i].arrival_time;
        p[i].response_time   = current_time - p[i].arrival_time;
        current_time        += p[i].burst_time;
        p[i].completion_time = current_time;
        p[i].turnaround_time = p[i].completion_time - p[i].arrival_time;
        p[i].waiting_time    = p[i].turnaround_time - p[i].burst_time;
    }
}

// --- SJF Non-preemptive: pick shortest available job ---
void schedule_sjf(Process p[], int n) {
    int current_time = 0, completed = 0;
    while (completed < n) {
        int idx = -1, min_burst = 99999;
        for (int i = 0; i < n; i++) {
            if (!p[i].is_completed && p[i].arrival_time <= current_time) {
                if (p[i].burst_time < min_burst ||
                   (p[i].burst_time == min_burst && idx != -1 && p[i].arrival_time < p[idx].arrival_time)) {
                    min_burst = p[i].burst_time;
                    idx = i;
                }
            }
        }
        if (idx != -1) {
            if (current_time < p[idx].arrival_time)
                current_time = p[idx].arrival_time;
            p[idx].response_time   = current_time - p[idx].arrival_time;
            current_time          += p[idx].burst_time;
            p[idx].completion_time = current_time;
            p[idx].turnaround_time = p[idx].completion_time - p[idx].arrival_time;
            p[idx].waiting_time    = p[idx].turnaround_time - p[idx].burst_time;
            p[idx].is_completed    = 1;
            completed++;
        } else {
            current_time++;
        }
    }
}

// --- Round Robin ---
void schedule_rr(Process p[], int n, int quantum) {
    int current_time = 0, completed = 0;
    int remaining[MAX_PROC];
    int first_run[MAX_PROC];
    for (int i = 0; i < n; i++) {
        remaining[i]  = p[i].burst_time;
        first_run[i]  = 1;
    }

    while (completed < n) {
        int any_ran = 0;
        for (int i = 0; i < n; i++) {
            if (remaining[i] <= 0 || p[i].arrival_time > current_time)
                continue;
            if (first_run[i]) {
                p[i].response_time = current_time - p[i].arrival_time;
                first_run[i] = 0;
            }
            int exec = (remaining[i] < quantum) ? remaining[i] : quantum;
            current_time  += exec;
            remaining[i]  -= exec;
            any_ran        = 1;
            if (remaining[i] == 0) {
                completed++;
                p[i].completion_time = current_time;
                p[i].turnaround_time = p[i].completion_time - p[i].arrival_time;
                p[i].waiting_time    = p[i].turnaround_time - p[i].burst_time;
            }
        }
        if (!any_ran) current_time++;
    }
}

// --- Priority Non-preemptive: lower number = higher priority ---
void schedule_priority(Process p[], int n) {
    int current_time = 0, completed = 0;
    while (completed < n) {
        int idx = -1, best = 99999;
        for (int i = 0; i < n; i++) {
            if (!p[i].is_completed && p[i].arrival_time <= current_time) {
                if (p[i].priority < best) {
                    best = p[i].priority;
                    idx  = i;
                }
            }
        }
        if (idx != -1) {
            if (current_time < p[idx].arrival_time)
                current_time = p[idx].arrival_time;
            p[idx].response_time   = current_time - p[idx].arrival_time;
            current_time          += p[idx].burst_time;
            p[idx].completion_time = current_time;
            p[idx].turnaround_time = p[idx].completion_time - p[idx].arrival_time;
            p[idx].waiting_time    = p[idx].turnaround_time - p[idx].burst_time;
            p[idx].is_completed    = 1;
            completed++;
        } else {
            current_time++;
        }
    }
}

// --- Gantt Chart (sequential / non-preemptive) ---
void print_gantt_chart(Process p[], int n, const char *algo) {
    printf("\n--- Gantt Chart: %s ---\n", algo);
    int time = 0;
    // find earliest arrival to start timeline
    for (int i = 0; i < n; i++)
        if (p[i].arrival_time < time || i == 0) time = p[i].arrival_time;

    for (int i = 0; i < n; i++) printf("P%-3d    ", p[i].pid);
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("%-8d", time);
        time += p[i].burst_time;
    }
    printf("%d\n", time);
}

// --- Metrics Table ---
void print_metrics(Process p[], int n, const char *algo) {
    float avg_wt = 0, avg_tat = 0, avg_rt = 0;
    int total_burst = 0, max_completion = 0;

    printf("\n--- Metrics: %s ---\n", algo);
    printf("%-6s  %-12s  %-6s  %-6s  %-6s\n", "PID",  "Type",  "WT",  "TAT", "RT");
    printf("%-6s  %-12s  %-6s  %-6s  %-6s\n", "----", "----",  "--",  "---", "--");

    for (int i = 0; i < n; i++) {
        printf("P%-5d  %-12s  %-6d  %-6d  %-6d\n",
               p[i].pid, p[i].type,
               p[i].waiting_time, p[i].turnaround_time, p[i].response_time);
        avg_wt  += p[i].waiting_time;
        avg_tat += p[i].turnaround_time;
        avg_rt  += p[i].response_time;
        total_burst    += p[i].burst_time;
        if (p[i].completion_time > max_completion)
            max_completion = p[i].completion_time;
    }

    avg_wt  /= n;
    avg_tat /= n;
    avg_rt  /= n;
    float cpu_util   = ((float)total_burst / max_completion) * 100.0f;
    float throughput = (float)n / max_completion;

    printf("\n%-24s %.2f min\n",   "Avg Waiting Time:",      avg_wt);
    printf("%-24s %.2f min\n",    "Avg Turnaround Time:",   avg_tat);
    printf("%-24s %.2f min\n",    "Avg Response Time:",     avg_rt);
    printf("%-24s %.2f%%\n",      "CPU Utilization:",       cpu_util);
    printf("%-24s %.2f jobs/min\n","Throughput:",            throughput);
}

// ================================================================
// MAIN
// ================================================================
int main(int argc, char *argv[]) {
    Process original[MAX_PROC], p[MAX_PROC];
    int n = 0;
    FILE *file = NULL;

    if (argc > 1) {
        file = fopen(argv[1], "r");
        if (!file) { printf("Error: could not open file '%s'.\n", argv[1]); return 1; }
        if (fscanf(file, "%d", &n) != 1 || n <= 0 || n > MAX_PROC) {
            printf("Error: invalid process count in file.\n");
            fclose(file);
            return 1;
        }
    } else {
        printf("\n================================================\n");
        printf("        Welcome to the Cyber Cafe!\n");
        printf("================================================\n");
        printf("How many customers are checking in today? (max 10): ");
        while (scanf("%d", &n) != 1 || n <= 0 || n > MAX_PROC) {
            flush_input();
            printf("Please enter a number between 1 and 10: ");
        }
        flush_input();
    }

    printf("\nAlright! Let's get everyone set up.\n");
    printf("------------------------------------------------\n");

    for (int i = 0; i < n; i++) {
        printf("\n  [ Customer %d of %d ]\n", i + 1, n);
        p[i].pid = i + 1;

        if (file) {
            if (fscanf(file, "%d %19s %d %d %d",
                    &p[i].pid, p[i].type,
                    &p[i].arrival_time, &p[i].burst_time, &p[i].priority) != 5) {
                printf("Error reading customer %d from file.\n", i + 1);
                fclose(file);
                return 1;
            }
        } else {
            // Activity type
            int choice = 0;
            printf("  Hey there! What brings you in today?\n");
            printf("    1. Gaming\n");
            printf("    2. Browsing the web\n");
            printf("    3. Printing documents\n");
            printf("    4. Downloading files\n");
            printf("  Your choice: ");
            while (scanf("%d", &choice) != 1 || choice < 1 || choice > 4) {
                flush_input();
                printf("  Please enter a number from 1 to 4: ");
            }
            flush_input();
            const char *types[] = {"Gaming", "Browsing", "Printing", "Downloading"};
            strncpy(p[i].type, types[choice - 1], 19);
            p[i].type[19] = '\0';

            // Arrival time
            printf("  When are you planning to arrive? (0 = right now, or enter a minute number): ");
            while (scanf("%d", &p[i].arrival_time) != 1 || p[i].arrival_time < 0) {
                flush_input();
                printf("  Please enter 0 or a positive minute number: ");
            }
            flush_input();

            // Burst time
            printf("  How long will you need a station? (in minutes): ");
            while (scanf("%d", &p[i].burst_time) != 1 || p[i].burst_time <= 0) {
                flush_input();
                printf("  Must be at least 1 minute: ");
            }
            flush_input();

            // Priority
            printf("  How urgent is this? (1 = very urgent, 5 = no rush): ");
            while (scanf("%d", &p[i].priority) != 1 || p[i].priority < 1 || p[i].priority > 5) {
                flush_input();
                printf("  Please enter a number between 1 and 5: ");
            }
            flush_input();
        }

        p[i].response_time   = -1;
        p[i].is_completed    = 0;
        p[i].completion_time = 0;
        p[i].turnaround_time = 0;
        p[i].waiting_time    = 0;

        printf("  Booked: %-12s | Arrives: min %-4d | Duration: %d min | Urgency: %d\n",
               p[i].type, p[i].arrival_time, p[i].burst_time, p[i].priority);
    }

    if (file) { fclose(file); file = NULL; }

    // Save originals before algorithms mutate the array
    for (int i = 0; i < n; i++) original[i] = p[i];

    printf("\nAll customers registered! Calculating schedules...\n");
    printf("=================================================================\n");

    reset_processes(original, p, n);
    schedule_fcfs(p, n);
    print_gantt_chart(p, n, "FCFS");
    print_metrics(p, n, "FCFS");

    reset_processes(original, p, n);
    schedule_sjf(p, n);
    print_gantt_chart(p, n, "SJF");
    print_metrics(p, n, "SJF");

    reset_processes(original, p, n);
    schedule_rr(p, n, 2);
    print_metrics(p, n, "Round Robin (Quantum = 2)");

    reset_processes(original, p, n);
    schedule_priority(p, n);
    print_gantt_chart(p, n, "Priority");
    print_metrics(p, n, "Priority");

    printf("\n=================================================================\n");
    printf("                     RECOMMENDATION\n");
    printf("=================================================================\n");
    printf("For a Cyber Cafe, Round Robin is the best choice.\n");
    printf("- Gaming and Browsing need quick responses -> RR keeps wait times low.\n");
    printf("- RR is fair: no single customer hogs the station.\n");
    printf("- SJF has lower average wait but can starve long downloads.\n");
    printf("- Priority works well if staff manually assigns urgency levels.\n");
    printf("=================================================================\n");

    return 0;
}
