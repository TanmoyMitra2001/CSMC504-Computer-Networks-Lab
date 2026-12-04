#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <sys/time.h>

#define DEST_PORT 80
#define SOURCE_PORT 12345
#define PACKET_SIZE 4096

// TCP pseudo-header for checksum calculation
struct pseudo_header {
    unsigned int source_address;
    unsigned int dest_address;
    unsigned char placeholder;
    unsigned char protocol;
    unsigned short tcp_length;
};

// Calculate checksum
unsigned short checksum(unsigned short *ptr, int nbytes)
{
    long sum = 0;
    unsigned short answer;

    while (nbytes > 1) {
        sum += *ptr++;
        nbytes -= 2;
    }

    if (nbytes == 1)
        sum += *(unsigned char *)ptr;

    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);

    answer = (unsigned short)(~sum);

    return answer;
}

int main(int argc, char *argv[])
{
    if (argc != 4) {
        printf("Usage: %s <source_ip> <destination_ip> <packet_count>\n",
               argv[0]);
        return 1;
    }

    char *src_ip = argv[1];
    char *dst_ip = argv[2];

    int packet_count = atoi(argv[3]);

    if (packet_count <= 0) {
        printf("Invalid packet count!\n");
        return 1;
    }

    int send_sock, recv_sock;

    struct sockaddr_in dest;

    char packet[PACKET_SIZE];
    char buffer[PACKET_SIZE];

    // Create raw socket for sending packets
    send_sock = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);

    if (send_sock < 0) {
        perror("Sending socket creation failed");
        return 1;
    }

    // Enable IP_HDRINCL
    int one = 1;

    if (setsockopt(send_sock, IPPROTO_IP, IP_HDRINCL,
                   &one, sizeof(one)) < 0) {
        perror("IP_HDRINCL failed");
        close(send_sock);
        return 1;
    }

    // Create raw socket for receiving TCP packets
    recv_sock = socket(AF_INET, SOCK_RAW, IPPROTO_TCP);

    if (recv_sock < 0) {
        perror("Receiving socket creation failed");
        close(send_sock);
        return 1;
    }

    // Set receive timeout
    struct timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;

    setsockopt(recv_sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    memset(&dest, 0, sizeof(dest));

    dest.sin_family = AF_INET;
    dest.sin_port = htons(DEST_PORT);

    if (inet_pton(AF_INET, dst_ip, &dest.sin_addr) != 1 ||
        inet_pton(AF_INET, src_ip, &(struct in_addr){0}) != 1) {
        printf("Invalid IP address!\n");
        close(send_sock);
        close(recv_sock);
        return 1;
    }

    printf("\nSending TCP packets from %s to %s\n",
           src_ip, dst_ip);

    printf("Destination Port: %d\n", DEST_PORT);
    printf("Number of packets: %d\n\n", packet_count);

    for (int i = 0; i < packet_count; i++) {

        memset(packet, 0, sizeof(packet));

        struct iphdr *ip = (struct iphdr *)packet;

        struct tcphdr *tcp =
            (struct tcphdr *)(packet + sizeof(struct iphdr));

        // Construct IP header
        ip->ihl = 5;
        ip->version = 4;
        ip->tos = 0;
        ip->tot_len = htons(sizeof(struct iphdr) +
                            sizeof(struct tcphdr));
        ip->id = htons(i + 1);
        ip->frag_off = htons(0);
        ip->ttl = 64;
        ip->protocol = IPPROTO_TCP;
        ip->check = 0;

        ip->saddr = inet_addr(src_ip);
        ip->daddr = inet_addr(dst_ip);

        // Calculate IP header checksum
        ip->check = checksum((unsigned short *)ip,
                             sizeof(struct iphdr));

        // Construct TCP header
        tcp->source = htons(SOURCE_PORT + i);
        tcp->dest = htons(DEST_PORT);

        tcp->seq = htonl(1000 + i);
        tcp->ack_seq = htonl(0);

        tcp->doff = 5;

        tcp->syn = 1;
        tcp->ack = 0;
        tcp->fin = 0;
        tcp->rst = 0;
        tcp->psh = 0;
        tcp->urg = 0;

        tcp->window = htons(5840);
        tcp->check = 0;
        tcp->urg_ptr = htons(0);

        // TCP checksum using pseudo-header
        struct pseudo_header psh;

        psh.source_address = inet_addr(src_ip);
        psh.dest_address = inet_addr(dst_ip);
        psh.placeholder = 0;
        psh.protocol = IPPROTO_TCP;
        psh.tcp_length = htons(sizeof(struct tcphdr));

        char pseudogram[sizeof(struct pseudo_header) +
                        sizeof(struct tcphdr)];

        memcpy(pseudogram, &psh, sizeof(psh));

        memcpy(pseudogram + sizeof(psh), tcp,
               sizeof(struct tcphdr));

        tcp->check = checksum((unsigned short *)pseudogram,
                              sizeof(pseudogram));

        // Send TCP packet
        if (sendto(send_sock, packet,
                   sizeof(struct iphdr) + sizeof(struct tcphdr),
                   0, (struct sockaddr *)&dest,
                   sizeof(dest)) < 0) {

            perror("Packet sending failed");
            continue;
        }

        printf("[SENT] TCP SYN Packet %d | %s:%d -> %s:%d\n",
               i + 1, src_ip, SOURCE_PORT + i,
               dst_ip, DEST_PORT);

        // Receive TCP response
        struct sockaddr_in sender;
        socklen_t sender_len = sizeof(sender);

        ssize_t data_size = recvfrom(
            recv_sock, buffer, sizeof(buffer), 0,
            (struct sockaddr *)&sender, &sender_len
        );

        if (data_size > 0) {

            struct iphdr *recv_ip = (struct iphdr *)buffer;

            int ip_header_len = recv_ip->ihl * 4;

            if (data_size < ip_header_len + sizeof(struct tcphdr))
                continue;

            struct tcphdr *recv_tcp =
                (struct tcphdr *)(buffer + ip_header_len);

            if (recv_ip->saddr == inet_addr(dst_ip) &&
                recv_tcp->dest == htons(SOURCE_PORT + i)) {

                printf("[RECEIVED] TCP Response from %s\n",
                       inet_ntoa(sender.sin_addr));

                printf("           Source Port: %u\n",
                       ntohs(recv_tcp->source));

                printf("           Destination Port: %u\n",
                       ntohs(recv_tcp->dest));

                if (recv_tcp->syn && recv_tcp->ack)
                    printf("           Flags: SYN-ACK\n");
                else if (recv_tcp->rst)
                    printf("           Flags: RST\n");
                else
                    printf("           TCP response received\n");

            } else {
                printf("[RECEIVED] Unmatched TCP packet\n");
            }

        } else {
            printf("[TIMEOUT] No TCP response for packet %d\n",
                   i + 1);
        }

        printf("\n");

        sleep(1);
    }

    close(send_sock);
    close(recv_sock);

    printf("TCP packet transmission completed.\n");

    return 0;
}
