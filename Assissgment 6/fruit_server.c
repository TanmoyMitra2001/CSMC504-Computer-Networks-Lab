#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define PORT 8080
#define MAX_FRUITS 5
#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024

struct Fruit {
    char name[30];
    int quantity;
    char last_sold[50];
};

struct Customer {
    char ip[INET_ADDRSTRLEN];
    int port;
};

static struct Fruit fruits[MAX_FRUITS] = {
    {"Apple", 20, "Never"},
    {"Banana", 30, "Never"},
    {"Orange", 25, "Never"},
    {"Mango", 15, "Never"},
    {"Grapes", 40, "Never"}
};

static struct Customer customers[MAX_CLIENTS];
static int customer_count = 0;

static int find_fruit(const char *name) {
    for (int i = 0; i < MAX_FRUITS; i++) {
        if (strcasecmp(fruits[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* A customer is identified by the source IP address and UDP source port. */
static void update_customer(const struct sockaddr_in *client) {
    char ip[INET_ADDRSTRLEN];

    if (inet_ntop(AF_INET, &client->sin_addr, ip, sizeof(ip)) == NULL) {
        return;
    }

    int port = ntohs(client->sin_port);

    for (int i = 0; i < customer_count; i++) {
        if (strcmp(customers[i].ip, ip) == 0 &&
            customers[i].port == port) {
            return; /* This customer has already been recorded. */
        }
    }

    if (customer_count < MAX_CLIENTS) {
        strcpy(customers[customer_count].ip, ip);
        customers[customer_count].port = port;
        customer_count++;
    }
}

static void display_records(void) {
    printf("\n========== FRUIT INVENTORY ==========\n");
    for (int i = 0; i < MAX_FRUITS; i++) {
        printf("Fruit: %-10s Quantity: %-3d Last sold: %s\n",
               fruits[i].name, fruits[i].quantity, fruits[i].last_sold);
    }
}

static void display_customers(void) {
    printf("\n========== UNIQUE CUSTOMERS ==========\n");
    for (int i = 0; i < customer_count; i++) {
        printf("<%s, %d>\n", customers[i].ip, customers[i].port);
    }
    printf("Total unique customers: %d\n", customer_count);
}

int main(void) {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("bind");
        close(sockfd);
        return EXIT_FAILURE;
    }

    printf("====================================\n");
    printf(" UDP FRUIT SERVER STARTED\n");
    printf(" Listening on port %d\n", PORT);
    printf("====================================\n");

    for (;;) {
        socklen_t client_len = sizeof(client_addr);
        memset(&client_addr, 0, sizeof(client_addr));
        memset(buffer, 0, sizeof(buffer));

        ssize_t received = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0,
                                    (struct sockaddr *)&client_addr,
                                    &client_len);
        if (received < 0) {
            perror("recvfrom");
            continue;
        }
        buffer[received] = '\0';

        char fruit_name[30];
        int quantity;
        int parsed = sscanf(buffer, "%29s %d", fruit_name, &quantity);

        printf("\nRequest received from %s:%u: %s\n",
               inet_ntoa(client_addr.sin_addr),
               (unsigned int)ntohs(client_addr.sin_port), buffer);

        if (parsed != 2 || quantity <= 0) {
            snprintf(response, sizeof(response),
                     "Invalid request. Total unique customers: %d",
                     customer_count);
        } else {
            int index = find_fruit(fruit_name);

            if (index < 0) {
                snprintf(response, sizeof(response),
                         "Sorry! Fruit not available. "
                         "Total unique customers: %d",
                         customer_count);
            } else if (fruits[index].quantity < quantity) {
                snprintf(response, sizeof(response),
                         "Sorry! Only %d %s available; purchase unsuccessful. "
                         "Total unique customers: %d",
                         fruits[index].quantity, fruits[index].name,
                         customer_count);
            } else {
                fruits[index].quantity -= quantity;

                time_t now = time(NULL);
                struct tm time_info;
                if (localtime_r(&now, &time_info) != NULL) {
                    strftime(fruits[index].last_sold,
                             sizeof(fruits[index].last_sold),
                             "%Y-%m-%d %H:%M:%S", &time_info);
                }

                update_customer(&client_addr);

                snprintf(response, sizeof(response),
                         "Purchase successful! %d %s purchased. "
                         "Remaining quantity: %d. "
                         "Total unique customers: %d",
                         quantity, fruits[index].name,
                         fruits[index].quantity, customer_count);
            }
        }

        if (sendto(sockfd, response, strlen(response), 0,
                   (struct sockaddr *)&client_addr, client_len) < 0) {
            perror("sendto");
        }

        printf("Server response: %s\n", response);
        display_records();
        display_customers();
        fflush(stdout);
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
