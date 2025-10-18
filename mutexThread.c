#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_customers        100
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
    pthread_mutex_t lock;  
} window;

window *windows;
int W;  

pthread_mutex_t  find_window = PTHREAD_MUTEX_INITIALIZER;  

// to find window with lightest workload
int find_lightest_window() 
{  //lock before finding the lightest workload 
    pthread_mutex_lock(&find_window);
    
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
    
    pthread_mutex_unlock(&find_window);
    return min_index;
}

// thread to process each customer
void* process_customer(void* arg) 
{
    customer *c = (customer*)arg;
    
    // find window with lightest workload 
    
    int assigned_window = find_lightest_window();
    c->assigned_window = assigned_window;
    window *w = &windows[assigned_window];
    
    // fill random numbers 
    for (int j = 0; j < Array_size; j++) 
    {
        c->numbers[j] = rand() % MAX_Ticket_Numbers;
    }
    
    // frequency 
    for (int j = 0; j < Array_size; j++) 
    {
        int value = c->numbers[j];
        if (value >= 0 && value < MAX_Ticket_Numbers) 
        {
            c->frequency[value]++;
        }
    }
    
    // Lock 
    pthread_mutex_lock(&w->lock);
    
    // update  counter 
    for (int j = 0; j < MAX_Ticket_Numbers; j++) 
    {
        w->counter[j] += c->frequency[j];
    }
    
    // Update window statistics (protected by mutex)
    w->total_workload += c->processing_time;
    w->num_served_customers++;
    
    pthread_mutex_unlock(&w->lock);
    
    // processing time
    usleep(c->processing_time * 1000);
    
    
    int* result = malloc(sizeof(int));
    *result = c->id;
    return result;
}

int main() 
{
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
        pthread_mutex_init(&windows[w].lock, NULL);  //intilize the mutex 
        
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
    
    // create threads 
    pthread_t *threads = (pthread_t *)malloc(N * sizeof(pthread_t));
    
    for (int i = 0; i < N; i++) {
      pthread_create(&threads[i], NULL, process_customer, &customers[i]);
    }
    
    // wait for all threads
    for (int i = 0; i < N; i++)
     {
        void *result;
        pthread_join(threads[i], &result);
        free(result);  // free 
    }
    
    // write results on file
    FILE *final_log = fopen("results_threadMutex.txt", "w");
 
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
    
    fclose(final_log);
    
    // cleanup
    for (int w = 0; w < W; w++) 
    {
        pthread_mutex_destroy(&windows[w].lock);
    }
    pthread_mutex_destroy(&find_window);  //destroy the mutex
    
    for (int i = 0; i < N; i++) 
    {
        free(customers[i].numbers);
    }
    free(customers);
    free(windows);
    free(threads);
    
    double executionTime = (double)(clock() - start_time) / CLOCKS_PER_SEC;
    printf("\nDone: see results_threadMutex.txt\n");
    printf("Execution Time: %.5f seconds\n", executionTime);
    
    return 0;
}
