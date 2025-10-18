// server.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

#define BUFFER_SIZE 4096
#define MAX_TICKET_NUM 1000
#define MAX_CUSTOMERS 1000
#define MAX_WINDOWS 50

typedef struct {
    int customer_id;
    int ticket_number;
    int service_time;
    int frequency[MAX_TICKET_NUM];
} CustomerData;

pthread_mutex_t time_mutex = PTHREAD_MUTEX_INITIALIZER;
double total_execution_time = 0.0;
int total_customers_processed = 0;
int EXPECTED_CUSTOMER_COUNT = 0;

void *client_handler(void *arg)
 {
    int newsockfd = *(int *)arg;
    free(arg);

    CustomerData customer;
    char buffer[BUFFER_SIZE];
    clock_t start_time = clock();

    int n = read(newsockfd, &customer, sizeof(CustomerData));
   
    printf("received customer %d data from client\n", customer.customer_id);

    //  processing time 
    usleep(customer.service_time * 1000);

    clock_t end_time = clock();
    double exec_time = (double)(end_time - start_time) / CLOCKS_PER_SEC;

    //  totals (thread-safe)
    pthread_mutex_lock(&time_mutex);
    total_execution_time += exec_time;
    total_customers_processed++;
    pthread_mutex_unlock(&time_mutex);

   
    FILE *file = fopen("server_results.txt", "a");
    if (file) {
       
        fprintf(file,
                "Customer %d -> Ticket %d | service_ms=%d | exec_time=%.5f sec | freq=(",
                customer.customer_id, customer.ticket_number,
                customer.service_time, exec_time);

        int first = 1;
        for (int k = 0; k < MAX_TICKET_NUM; k++) 
        {
            int c = customer.frequency[k];
            if (c > 0) 
            {
                if (!first) fprintf(file, ", ");
                fprintf(file, "%d:%d", k, c);
                first = 0;
            }
        }
        fprintf(file, ")\n\n");
        fclose(file);
    }

    printf(" customer %d processed in %.5f seconds\n",
           customer.customer_id, exec_time);

    // ack to client
    snprintf(buffer, sizeof(buffer),
             "Customer %d processed in %.5f seconds",
             customer.customer_id, exec_time);
    write(newsockfd, buffer, strlen(buffer));

    close(newsockfd);

    // if this was the last  customer, print one final summary
    pthread_mutex_lock(&time_mutex);
    if (total_customers_processed == EXPECTED_CUSTOMER_COUNT) 
    {
        printf("\nAll Customers Processed............\n");
        printf("Total customers: %d\n", total_customers_processed);
        printf("Total execution time: %.5f seconds\n", total_execution_time);
     
    }
    pthread_mutex_unlock(&time_mutex);

    return NULL;
}

int main(int argc, char *argv[]) 
{
    int sockfd, newsockfd, portno;
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;

    if (argc < 2) 
    {
        printf("Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    portno = atoi(argv[1]);

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) 
    {
        perror("ERROR opening socket");
        exit(1);
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(portno);
    serv_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) 
    {
        perror("ERROR on binding");
        exit(1);
    }

    listen(sockfd, 5);
    clilen = sizeof(cli_addr);
    printf("Customer Server is ON on port %d...\n", portno);

    FILE *file = fopen("server_results.txt", "w");
    if (file) {
        fprintf(file, "=== SERVER is on ===\n");
        fclose(file);
    }

    // accept customers:
    newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);
  
    printf("server will process %d customers in total.\n", EXPECTED_CUSTOMER_COUNT);

    //   each customer on its connection (thread)
    while (1) //avaiablity
    { 
        newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);
        if (newsockfd < 0) {
            perror("ERROR on accept");
            continue;
        }

        int *client_sock = (int *)malloc(sizeof(int));
        if (!client_sock) {
            printf("memory allocation failed\n");
            close(newsockfd);
            continue;
        }
        *client_sock = newsockfd;

        pthread_t thread_id;
        pthread_create(&thread_id, NULL, client_handler, client_sock) ;
        pthread_detach(thread_id);
    }

    // dead code
    pthread_mutex_destroy(&time_mutex);
    close(sockfd);
    return 0;
}

