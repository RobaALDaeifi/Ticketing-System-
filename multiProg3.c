#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_customers 1000
#define Array_size 1000
#define MAX_ticket_nums 1000

typedef struct {
    int customer_id;
    int ticket_number;
    int *random_numbers;
    int window_id;
    int service_time;
    int freq_count[MAX_ticket_nums];
} Customer;

void handelCustomer(Customer *cust)
 {
    int i;
    // generate random numbers for the customer:
    for (i = 0; i < Array_size ; i++) 
    {
        cust->random_numbers[i] = rand() % MAX_ticket_nums;
    }
    
    // Count frequencies
    for (i = 0; i < Array_size ; i++) 
    {
        int num = cust->random_numbers[i];
        if (num >= 0 && num < MAX_ticket_nums)
         { // just to be safe
            cust->freq_count[num]++;
        }
    }
    
    // Sleep for the processing time (converting ms to microseconds)
    usleep(cust->service_time * 1000);
    
    // write results to file
    FILE *output_file = fopen("resultsFork.txt", "a");
    if (output_file != NULL)
     {
        fprintf(output_file, "Customer %d -> Window %d | ticket=%d | service_ms=%d | freq=(",
                cust->customer_id, cust->window_id, cust->ticket_number, cust->service_time);
        int j;
        for (j = 0; j < MAX_ticket_nums; j++)
        {
            if (j > 0) fprintf(output_file, ", ");
            fprintf(output_file, "%d:%d", j, cust->freq_count[j]);
        }
        fprintf(output_file, ")\n");
        fclose(output_file);
    }
}

int main() {
    clock_t program_start = clock();
    srand(time(NULL));
    
    // generating random number of customers
    int num_customers = (rand() % MAX_customers) + 1;
    printf("number of customers: %d\n", num_customers);

    
    // dynamic memory allocation
    Customer *customerList = (Customer *)malloc(num_customers * sizeof(Customer));
    
    // Initialize each customers data
    int i;
    for (i = 0; i < num_customers; i++) 
    {
        customerList[i].customer_id = i;
        customerList[i].window_id = i;
        customerList[i].ticket_number = rand() % MAX_ticket_nums;
        customerList[i].service_time = 50 + (rand() % 100); // between 50-149 ms
        customerList[i].random_numbers = (int *)malloc(Array_size * sizeof(int));
        
        // initialize frequency array
        int k;
        for (k = 0; k < MAX_ticket_nums; k++) 
        {
            customerList[i].freq_count[k] = 0;
        }
    }
    
    // clear  the results file
    FILE *output_file = fopen("resultsFork.txt", "w");
    if (output_file) 
    {
        fclose(output_file);
    }
    
    int window_tracking[MAX_customers];
    for (i = 0; i < MAX_customers; i++) 
    {
        window_tracking[i] = 0;
    }
    
    // fork : process for each customer
    for (i = 0; i < num_customers; i++) 
    {
        pid_t pid = fork();
        if (pid < 0)
        {
            printf("Error fork failed   %d\n", i);
            continue;
        } 
        else if (pid == 0)
         {
            handelCustomer(&customerList[i]);
            exit(0); // child exits
        } 
        else 
        {
            // Parent process
            window_tracking[i] = 1;
        }
    }
    
    // wait child process
    for (i = 0; i < num_customers; i++) 
    {
        wait(NULL);
    }
    
    // some statistics calculation
    int total_windows_used = num_customers;
    int *customers_per_window = (int *)calloc(total_windows_used, sizeof(int));
    
    // each window served customer
    for (i = 0; i < total_windows_used; i++)
    {
        customers_per_window[i] = 1;
    }
    
    // cleanup
    for (i = 0; i < num_customers; i++) 
    {
        free(customerList[i].random_numbers);
    }
    free(customerList);
    free(customers_per_window);
    
    clock_t program_end = clock();
    double total_time = (double)(program_end - program_start) / CLOCKS_PER_SEC;
    
    printf("\nDone: see resultsFork.txt\n");
    printf("Exceution time: %.5f seconds\n", total_time);
    
    return 0;
}
