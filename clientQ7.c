#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <time.h>

#define MAX_TICKET_NUM 1000
#define ARRAY_SIZE 1000
#define MAX_CUSTOMERS 50

typedef struct {
    int customer_id;
    int ticket_number;
    int service_time;
    int frequency[MAX_TICKET_NUM];
} CustomerData;

int main(int argc, char *argv[]) {
    int sockfd, portno, n;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    char buffer[256];

    if (argc < 3) {
        printf("use: %s <hostname> <port>\n", argv[0]);
        exit(1);
    }

    portno = atoi(argv[2]);

    srand(time(NULL));
    int num_customers = (rand() % MAX_CUSTOMERS) + 1;
    printf("Number of customers: %d\n", num_customers);

    CustomerData *customers = (CustomerData *)malloc(num_customers * sizeof(CustomerData));
    
    for (int i = 0; i < num_customers; i++) 
    {
        customers[i].customer_id = i + 1;
        customers[i].ticket_number = rand() % MAX_TICKET_NUM;
        customers[i].service_time = 50 + (rand() % 100);

        for (int j = 0; j < MAX_TICKET_NUM; j++) 
        {
            customers[i].frequency[j] = 0;
        }

        for (int j = 0; j < ARRAY_SIZE; j++)
         {
            int value = rand() % MAX_TICKET_NUM;
            customers[i].frequency[value]++;
        }
    }

   
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    server = gethostbyname(argv[1]);
    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(portno);
    connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    write(sockfd, &num_customers, sizeof(int));
    close(sockfd);

    // send each customer
    for (int i = 0; i < num_customers; i++) 
    {
        sockfd = socket(AF_INET, SOCK_STREAM, 0);
       
        server = gethostbyname(argv[1]);
       
        bzero((char *)&serv_addr, sizeof(serv_addr));
        serv_addr.sin_family = AF_INET;
        bcopy((char *)server->h_addr,
              (char *)&serv_addr.sin_addr.s_addr,
              server->h_length);
        serv_addr.sin_port = htons(portno);

        if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            printf("ERROR connecting for customer %d\n", i + 1);
            close(sockfd);
            continue;
        }

        printf("sending customer %d (ticket %d, time %d ms)\n",
               customers[i].customer_id, customers[i].ticket_number, customers[i].service_time);

        write(sockfd, &customers[i], sizeof(CustomerData));
      

        bzero(buffer, sizeof(buffer));
        read(sockfd, buffer, sizeof(buffer) - 1);
       
         printf("Server response: %s\n", buffer);

        close(sockfd);
        usleep(100000); // 100 ms  delay
    }

    free(customers);
    printf("All the %d customers sent\n", num_customers);
    return 0;
}

