#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <sys/socket.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define TIMEOUT_SEC 5
//#define PACKET_SIZE 64

struct icmp_echo_request {
	struct icmphdr header;
	char data[];
};

unsigned short checksum(void *b, int len) {
	unsigned short *buf = b;
	unsigned int sum = 0;
	unsigned short result;

	for (sum = 0; len > 1; len -= 2) {
		sum += *buf++;
	}

	if (len == 1) {
		sum += *(unsigned char *)buf;
	}

	sum = (sum >> 16) + (sum & 0xFFFF);
	sum += (sum >> 16);
	result = ~sum;
	return result;
}

int init_raw_socket(int ttl) {
	int sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);

	if (sockfd < 0) {
		printf("Socket creation failed\n");
		return -1;
	}

	struct timeval timeout;
	timeout.tv_sec = TIMEOUT_SEC;
	timeout.tv_usec = 0;
	if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout)) < 0) {
		printf("Set socket options failed\n");
		return -1;
	}

	if (ttl > 0) {
		if (setsockopt(sockfd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl)) != 0) {
			printf("Set TTL option failed\n");
			close(sockfd);
			return -1;
		}
	}

	return sockfd;
}

void prep_packet(char *buffer, int seq, int data_len) {
	int packet_size = sizeof(struct icmp_echo_request) + data_len;
	memset(buffer, 0, packet_size);

	struct icmp_echo_request *packet = (struct icmp_echo_request *)buffer;
	packet->header.type = ICMP_ECHO;
	packet->header.code = 0;
	packet->header.un.echo.id = htons(getpid() & 0xFFFF);
	packet->header.un.echo.sequence = htons(seq);

	memset(packet->data, 0xA5, data_len); // Fill data with pattern

	packet->header.checksum = 0;
	packet->header.checksum = checksum(packet, packet_size);
}