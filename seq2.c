#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_customers   1000
#define MAX_windows     50
#define Array_size     1000          // each customer has 1000 numbers
#define MAX_Ticket_Numbers  1000     //each array has generates till 1000

typedef struct {
    int id;
    int ticket;
    int *arr;    // array of random numbers for each customer
    
} customer;

typedef struct {
    int id;
    int counter[MAX_Ticket_Numbers];  
    int Num_served_customers;
    
} window;

//  initialize a customer with random numbers of the array

static void getCustomers(customer *c)
{
    c->ticket = rand() % MAX_Ticket_Numbers;
    c->arr = (int*)malloc(sizeof(int) * Array_size);
    
    // generate random numbers for this customer in the array
    for (int i = 0; i < Array_size; i++)
     {
        c->arr[i] = rand() % MAX_Ticket_Numbers;
    }
}

// clean up memory for customers 
static void freeCustomers(customer *customers, int num_customers)
{
    for (int i = 0; i < num_customers; i++){
        free(customers[i].arr); 
    }
}

int main()
{
      srand(time(NULL));
     clock_t start_time = clock();
     
    int N = (rand() % MAX_customers) + 1;  
    int M = (rand() % MAX_windows) + 1;    
      
    customer *customers = (customer*)malloc(sizeof(customer) * N);
    window *windows = (window*)malloc(sizeof(window) * M);
      
    // initialize all windows
    for (int w = 0; w < M; w++) 
    {
        windows[w].id = w;  
        windows[w].Num_served_customers = 0;
        for (int k = 0; k < MAX_Ticket_Numbers; k++) {
            windows[w].counter[k] = 0;  // initialize the frequency counters
        }
    }
        // open main results file 
    FILE *file = fopen("results.txt", "w");
 
    clock_t t0 = clock();  // start the timer
       
    // process each customer
    for (int i = 0; i < N; i++) 
    {
        customers[i].id = i;
        getCustomers(&customers[i]);

        // assign customer to window 
        int assigned = i % M;
        window *w = &windows[assigned];
        w->Num_served_customers++;
        
        // count the frequency of each ticket number for this customer
        
        int freq_local[MAX_Ticket_Numbers] = {0};
        for (int j = 0; j < Array_size; ++j) 
        {
            int v = customers[i].arr[j];
            if (v >= 0 && v < MAX_Ticket_Numbers) {
                freq_local[v]++;
                w->counter[v]++;  //  update windows global counter
            }
        }
        
        int service_timeMs = 50 + (rand() % 100);  // random service time
        
        // Log the customer service details
        fprintf(file, "Customer %d -> Window %d | ticket=%d | service_ms=%d | freq=(",
                customers[i].id, w->id, customers[i].ticket, service_timeMs);
        for (int k = 0; k < MAX_Ticket_Numbers; k++)
         {
            if (k) fprintf(file, ", ");
            fprintf(file, "%d:%d", k, freq_local[k]);
        }
        fprintf(file, ")\n");
    }
        
    clock_t t1 = clock();
    
    double total_time = (double)(t1 - t0) / CLOCKS_PER_SEC;
    
    printf("Done. See: results.txt\nNumber of customers = %d\nNumber of Windows= %d\ntotal_time=%.6f sec\n ",
          N , M, total_time);
           
    // Show how many customers each window served 
    for(int w = 0; w < M; w++)
    {
        printf("Window %d served %d customers\n", windows[w].id, windows[w].Num_served_customers); 
    }

    fclose(file);
    freeCustomers(customers, N);  
    free(customers);
    free(windows);
    
    return 0;
    }
