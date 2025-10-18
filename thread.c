#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_customers        1000
#define Array_size           1000
#define MAX_Ticket_Numbers   1000

typedef struct {
    int id;
    int ticket;
    int *numbers;
    int assigned_window;
    int processing_time;
    int frequency[MAX_Ticket_Numbers];
} customer;

typedef struct {
    int id;
    int counter[MAX_Ticket_Numbers];
    int num_served_customers;
    int total_workload;
} window;


window *windows;
int W;  // number of windows

//  to find window with lightest workload
int find_lightest_window() {
    int min_workload = windows[0].total_workload;
    int min_index = 0;
    
    for (int i = 1; i < W; i++)
     {
        if (windows[i].total_workload < min_workload) 
        {
            min_workload = windows[i].total_workload;
            min_index = i;
        }
    }
    return min_index;
}

// thread  to process each customer
void* process_customer(void* arg) 
{
    customer *c = (customer*)arg;
    
    // find  window with lightest workload - we may have a race condition
    int assigned_window = find_lightest_window();
    c->assigned_window = assigned_window;
    window *w = &windows[assigned_window];
    
    //  fill random numbers for this customer
    for (int j = 0; j < Array_size; j++) 
    {
        c->numbers[j] = rand() % MAX_Ticket_Numbers;
    }
    
    //  frequency 
    for (int j = 0; j < Array_size; j++) 
    {
        int value = c->numbers[j];
        if (value >= 0 && value < MAX_Ticket_Numbers) 
        {
            c->frequency[value]++;
            w->counter[value]++;  //  threads updating same window counter
        }
    }
    
    // update window statistics 
    w->total_workload += c->processing_time;  // race: the threads are updating same workload
    w->num_served_customers++;               // race: the threads are updating same counter
    
    //  processing time
    usleep(c->processing_time * 1000);
    
    //  result for main thread
    int* result = malloc(sizeof(int));
    *result = c->id;
    return result;
}

int main() {
    clock_t start_time = clock();
    srand(time(NULL));

    int N = (rand() % MAX_customers) + 1;
    W = (rand() % 50) + 1;
    
    printf("Number of customers: %d\n", N);
    printf("Number of Windows: %d\n", W);
    
    // dynamic memory allocation for windows
    windows = (window *)malloc(W * sizeof(window));
    customer *customers = (customer *)malloc(N * sizeof(customer));
    
    // initialize windows
    for (int w = 0; w < W; w++) 
    {
        windows[w].id = w;
        windows[w].num_served_customers = 0;
        windows[w].total_workload = 0;
        for (int k = 0; k < MAX_Ticket_Numbers; k++) 
        {
            windows[w].counter[k] = 0;
        }
    }
    
    // initialize customers
    for (int i = 0; i < N; i++) 
    {
        customers[i].id = i;
        customers[i].ticket = rand() % MAX_Ticket_Numbers;
        customers[i].processing_time = 50 + (rand() % 100);
        customers[i].numbers = (int *)malloc(Array_size * sizeof(int));
        for (int k = 0; k < MAX_Ticket_Numbers; k++) 
        {
            customers[i].frequency[k] = 0;
        }
    }
    
    // create threads for each customer
    pthread_t *threads = (pthread_t *)malloc(N * sizeof(pthread_t));
    
    for (int i = 0; i < N; i++) 
    {
       pthread_create(&threads[i], NULL, process_customer, &customers[i]);
    }
    
    // wait for all threads to finish
    for (int i = 0; i < N; i++) 
    {
        void *result;
        pthread_join(threads[i], &result);
        free(result);  // free the thread result
    }
    
    // write results on file
    FILE *final_log = fopen("results_threaded.txt", "w");
    if (!final_log) 
    {
        printf("Error opening file!\n");
        exit(EXIT_FAILURE);
    }
    
    for (int i = 0; i < N; i++) 
    {
        customer *c = &customers[i];
        fprintf(final_log, "Customer %d -> Window %d | ticket=%d | service_ms=%d | freq=(",
                c->id, c->assigned_window, c->ticket, c->processing_time);
        
        for (int k = 0; k < MAX_Ticket_Numbers; k++) 
        {
            if (k > 0) fprintf(final_log, ", ");
            fprintf(final_log, "%d:%d", k, c->frequency[k]);
        }
        fprintf(final_log, ")\n");
    }  
   
   /* 
    // checking for race condition: the total customers should equal N
  int total_customers_served = 0;
    int total_workload_all_windows = 0;
    for (int w = 0; w < W; w++) 
    {
        total_customers_served += windows[w].num_served_customers;
        total_workload_all_windows += windows[w].total_workload;
    }
   
    printf("Total customers served: %d (Expected: %d)\n", total_customers_served, N);
    fclose(final_log);*/
    
    // Cleanup
    for (int i = 0; i < N; i++) 
    {
        free(customers[i].numbers);
    }
    free(customers);
    free(windows);
    free(threads);
    
    double executionTime = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    printf("\nDone: see results_threaded.txt\n");
    printf("Execution Time: %.5f seconds\n", executionTime);
   
    
    return 0;
}
