#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define MAX_CLIENTS 100

typedef struct {
    char name[30];
    int quantity;
    char last_sold[50];
} Fruit;

typedef struct {
    char ip[INET_ADDRSTRLEN];
    int port;
} Customer;

Fruit fruits[] = {
    {"Apple", 10, "Not sold yet"},
    {"Banana", 15, "Not sold yet"},
    {"Orange", 20, "Not sold yet"},
    {"Mango", 12, "Not sold yet"}
};

int fruit_count = 4;

Customer customers[MAX_CLIENTS];
int customer_count = 0;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void add_customer(char *ip, int port)
{
    int i;

    for (i = 0; i < customer_count; i++) {
        if (strcmp(customers[i].ip, ip) == 0 &&
            customers[i].port == port)
            return;
    }

    if (customer_count < MAX_CLIENTS) {
        strcpy(customers[customer_count].ip, ip);
        customers[customer_count].port = port;
        customer_count++;
    }
}

void display_customers()
{
    printf("\nUnique Customers:\n");

    for (int i = 0; i < customer_count; i++) {
        printf("<%s, %d>\n",
               customers[i].ip,
               customers[i].port);
    }

    printf("Total unique customers: %d\n", customer_count);
}

void *handle_client(void *arg)
{
    int client_sock = *(int *)arg;
    free(arg);

    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);

    getpeername(client_sock, (struct sockaddr *)&addr, &len);

    char ip[INET_ADDRSTRLEN];
    strcpy(ip, inet_ntoa(addr.sin_addr));

    int port = ntohs(addr.sin_port);

    char buffer[1024];

    while (1) {
        memset(buffer, 0, sizeof(buffer));

        int n = recv(client_sock, buffer, sizeof(buffer) - 1, 0);

        if (n <= 0)
            break;

        char fruit[30];
        int quantity;

        if (sscanf(buffer, "%29s %d", fruit, &quantity) != 2 ||
            quantity <= 0) {
            send(client_sock, "Invalid request\n", 16, 0);
            continue;
        }

        pthread_mutex_lock(&lock);

        add_customer(ip, port);

        int found = 0;
        char response[1024];

        for (int i = 0; i < fruit_count; i++) {

            if (strcasecmp(fruits[i].name, fruit) == 0) {

                found = 1;

                if (fruits[i].quantity >= quantity) {

                    fruits[i].quantity -= quantity;

                    time_t now = time(NULL);
                    struct tm *t = localtime(&now);

                    strftime(fruits[i].last_sold,
                             sizeof(fruits[i].last_sold),
                             "%Y-%m-%d %H:%M:%S", t);

                    snprintf(response, sizeof(response),
                        "Purchase successful!\n"
                        "Fruit: %s\n"
                        "Remaining quantity: %d\n"
                        "Last sold: %s\n",
                        fruits[i].name,
                        fruits[i].quantity,
                        fruits[i].last_sold);

                } else {

                    snprintf(response, sizeof(response),
                        "Regret! Only %d %s available.\n",
                        fruits[i].quantity,
                        fruits[i].name);
                }

                break;
            }
        }

        if (!found) {
            snprintf(response, sizeof(response),
                     "Fruit not found!\n");
        }

        display_customers();

        char final_response[1200];

        snprintf(final_response, sizeof(final_response),
                 "%sTotal unique customers: %d\n",
                 response, customer_count);

        pthread_mutex_unlock(&lock);

        send(client_sock, final_response,
             strlen(final_response), 0);
    }

    close(client_sock);
    return NULL;
}

int main()
{
    int server_sock;
    struct sockaddr_in server_addr;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_sock, (struct sockaddr *)&server_addr,
         sizeof(server_addr));

    listen(server_sock, 10);

    printf("TCP Fruit Server running on port %d...\n", PORT);

    while (1) {

        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);

        int *client_sock = malloc(sizeof(int));

        *client_sock = accept(server_sock,
            (struct sockaddr *)&client_addr, &addr_len);

        if (*client_sock < 0) {
            free(client_sock);
            continue;
        }

        pthread_t thread;

        pthread_create(&thread, NULL,
                       handle_client, client_sock);

        pthread_detach(thread);
    }

    close(server_sock);
    return 0;
}