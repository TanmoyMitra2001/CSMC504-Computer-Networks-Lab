#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>

// Calculate checksum
unsigned short checksum(unsigned short *buf, int len)
{
    unsigned long sum = 0;

    while (len > 1) {
        sum += *buf++;
        len -= 2;
    }

    if (len == 1)
        sum += *(unsigned char *)buf;

    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);

    return (unsigned short)(~sum);
}

int main()
{
    int sock;
    char packet[4096];

    struct sockaddr_in dest;

    struct iphdr *ip = (struct iphdr *)packet;
    struct icmphdr *icmp =
        (struct icmphdr *)(packet + sizeof(struct iphdr));

    memset(packet, 0, sizeof(packet));

    // Create raw socket
    sock = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);

    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    // Enable custom IP header
    int one = 1;
    setsockopt(sock, IPPROTO_IP, IP_HDRINCL,
               &one, sizeof(one));

    // Destination address
    dest.sin_family = AF_INET;
    dest.sin_port = 0;
    inet_pton(AF_INET, "8.8.8.8", &dest.sin_addr);

    // Custom IP Header
    ip->version = 4;
    ip->ihl = 5;
    ip->tos = 0;
    ip->tot_len = htons(sizeof(struct iphdr) +
                        sizeof(struct icmphdr));
    ip->id = htons(12345);
    ip->frag_off = 0;
    ip->ttl = 64;
    ip->protocol = IPPROTO_ICMP;
    ip->saddr = inet_addr("192.168.1.100");
    ip->daddr = dest.sin_addr.s_addr;

    ip->check = 0;
    ip->check = checksum((unsigned short *)ip,
                         sizeof(struct iphdr));

    // Custom ICMP Header
    icmp->type = ICMP_ECHO;
    icmp->code = 0;
    icmp->un.echo.id = htons(1000);
    icmp->un.echo.sequence = htons(1);
    icmp->checksum = 0;

    icmp->checksum = checksum(
        (unsigned short *)icmp,
        sizeof(struct icmphdr));

    // Send packet
    if (sendto(sock, packet,
               sizeof(struct iphdr) + sizeof(struct icmphdr),
               0, (struct sockaddr *)&dest,
               sizeof(dest)) < 0) {

        perror("Packet sending failed");
        close(sock);
        return 1;
    }

    printf("Custom ICMP packet sent successfully!\n");
    printf("Source IP      : 192.168.1.100\n");
    printf("Destination IP : 8.8.8.8\n");
    printf("ICMP Type      : Echo Request\n");
    printf("ICMP Code      : 0\n");
    printf("TTL            : 64\n");

    close(sock);

    return 0;
}
