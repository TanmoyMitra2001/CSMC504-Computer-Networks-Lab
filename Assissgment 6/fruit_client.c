#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    int sockfd;
    struct sockaddr_in server_addr;
    socklen_t server_len = sizeof(server_addr);
    char fruit[30];
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <server-IP>\n", argv[0]);
        return EXIT_FAILURE;
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, argv[1], &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IP address: %s\n", argv[1]);
        close(sockfd);
        return EXIT_FAILURE;
    }

    printf("UDP Fruit Client Started\n");

    for (;;) {
        int quantity;

        printf("\nEnter fruit name (or exit): ");
        fflush(stdout);

        if (scanf("%29s", fruit) != 1) {
            break;
        }

        if (strcasecmp(fruit, "exit") == 0) {
            break;
        }

        printf("Enter quantity: ");
        fflush(stdout);

        if (scanf("%d", &quantity) != 1) {
            fprintf(stderr, "Invalid quantity input.\n");
            break;
        }

        snprintf(buffer, sizeof(buffer), "%s %d", fruit, quantity);

        if (sendto(sockfd, buffer, strlen(buffer), 0,
                   (struct sockaddr *)&server_addr, server_len) < 0) {
            perror("sendto");
            continue;
        }

        memset(response, 0, sizeof(response));
        ssize_t received = recvfrom(sockfd, response, sizeof(response) - 1, 0,
                                    NULL, NULL);
        if (received < 0) {
            perror("recvfrom");
            continue;
        }

        response[received] = '\0';
        printf("\nServer response: %s\n", response);
    }

    close(sockfd);
    printf("Client disconnected.\n");
    return EXIT_SUCCESS;
}
