#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#define MAX_CUSTOMERS 1000
#define RAND_ARRAY_SIZE 1000
#define MAX_TICKET_VAL 1000

typedef struct {
    int customer_id;
    int ticket_number;
    int *random_vals;
    int assigned_window;
    int service_delay;
    int freq_map[MAX_TICKET_VAL];  
} Customer;

typedef struct {
    int customer_id;
    int window_id;
    int ticket_number;
    int service_time;
    int freq_snapshot[MAX_TICKET_VAL];
} CustomerResult;

void process_customer(Customer *cust, int write_fd)
{
    // fill in random values
    for (int i = 0; i < RAND_ARRAY_SIZE; ++i) {
        cust->random_vals[i] = rand() % MAX_TICKET_VAL;
    }

    //  frequency counter
    for (int i = 0; i < RAND_ARRAY_SIZE; ++i) {
        int n = cust->random_vals[i];
        if (n >= 0 && n < MAX_TICKET_VAL) {
            cust->freq_map[n]++;
        }
    }

    // simulate service time using sleep: convert ms
    usleep(cust->service_delay * 1000);

    // collect results and give it back to parent through the  pipe
    CustomerResult result;
    result.customer_id = cust->customer_id;
    result.window_id = cust->assigned_window;
    result.ticket_number = cust->ticket_number;
    result.service_time = cust->service_delay;
    memcpy(result.freq_snapshot, cust->freq_map, sizeof(cust->freq_map));

    write(write_fd, &result, sizeof(CustomerResult));
    close(write_fd);

    // child  exit
    exit(0);
}

int main()
{
    clock_t start_time = clock();
    srand(time(NULL));

//keeping under 100 because of the FD issue
    int customer_count = (rand() % 100) + 1; 
    printf("number of customers: %d\n", customer_count);

    Customer *customers = malloc(sizeof(Customer) * customer_count);
    CustomerResult all_results[customer_count];

    for (int i = 0; i < customer_count; ++i) 
    {
        customers[i].customer_id = i;
        customers[i].assigned_window = i % 10; //  windows the max is 10
        customers[i].ticket_number = rand() % MAX_TICKET_VAL;
        customers[i].service_delay = 50 + (rand() % 100); // service delay in ms
        customers[i].random_vals = malloc(sizeof(int) * RAND_ARRAY_SIZE);

        
        for (int k = 0; k < MAX_TICKET_VAL; k++) 
        {
            customers[i].freq_map[k] = 0;
        }
    }

    int done_count = 0;
    int batch_limit = 20; //  to control the process load

    while (done_count < customer_count) 
    {
        int batch_actual = (customer_count - done_count > batch_limit) ? batch_limit : (customer_count - done_count);
        int pipes[batch_actual][2];

        for (int i = 0; i < batch_actual; ++i) 
        {
            if (pipe(pipes[i]) < 0) 
            {
                printf("pipe error\n");
                exit(EXIT_FAILURE);
            }
        }

        for (int i = 0; i < batch_actual; ++i) 
        {
            int idx = done_count + i;
            pid_t pid = fork();

            if (pid < 0) 
            {
                fprintf(stderr, "fork failed for customer #%d\n", idx);
                continue;
            }

            if (pid == 0) 
            {
                // child
                close(pipes[i][0]); // don't read
                process_customer(&customers[idx], pipes[i][1]);
            } else {
                // parent
                close(pipes[i][1]); 
            }
        }

        // get reults form the child
        for (int i = 0; i < batch_actual; ++i) 
        {
            int idx = done_count + i;
            read(pipes[i][0], &all_results[idx], sizeof(CustomerResult));
            close(pipes[i][0]);
        }

        for (int i = 0; i < batch_actual; ++i) 
        {
            wait(NULL); //  until child finishes
        }

        done_count += batch_actual;
        printf("processed %d/%d customers...\n", done_count, customer_count);
    }

    //  write everything to a file
    FILE *file = fopen("resultsIPC.txt", "w");
    if (!file) 
    {
        printf("can't open output file");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < customer_count; ++i) 
    {
        fprintf(file, "Customer %d -> Window %d | ticket=%d | service_ms=%d | freq=(",
                all_results[i].customer_id,
                all_results[i].window_id,
                all_results[i].ticket_number,
                all_results[i].service_time);

        for (int j = 0; j < MAX_TICKET_VAL; j++) 
        {
            if (j > 0) fprintf(file, ", ");
            fprintf(file, "%d:%d", j, all_results[i].freq_snapshot[j]);
        }
        fprintf(file, ")\n");
    }

    fclose(file);

    // free
    for (int i = 0; i < customer_count; i++) 
    {
        free(customers[i].random_vals);
    }
    free(customers);

    double TIME = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    printf("\nDone: see resultsIPC.txt\n");
    printf("Execution Time: %.5f seconds\n", TIME);

    return 0;
}

