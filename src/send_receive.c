#include <netinet/ip_icmp.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>
#include <string.h>
#include <stdlib.h>
#include "../include/dns_resolving.h"
#include "../include/icmp.h"

int tx_count = 0;
int rx_count = 0;

int sent_packet(int sockfd, struct sockaddr_in *dest_addr, char *packet, int packet_size) {
	int current_ttl;
	socklen_t len = sizeof(current_ttl);
	int bytes_sent = sendto(sockfd, packet, packet_size, 0, (struct sockaddr *)dest_addr, sizeof(*dest_addr));
	if (bytes_sent < 0) {
		printf("sendto failed\n");
		return 1;
	}

	char ip_str[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &(dest_addr->sin_addr), ip_str, INET_ADDRSTRLEN);
	char *hostname = reverse_dns_lookup(ip_str);

	getsockopt(sockfd, IPPROTO_IP, IP_TTL, &current_ttl, &len);

	printf("PING: Sent %d bytes to %s %s ttl=%d\n", bytes_sent, hostname ? hostname : ip_str, ip_str, current_ttl);

	return bytes_sent;
}

int receive_packet(int sockfd, char *buffer, int buffer_size, struct sockaddr_in *src_addr) {
	socklen_t addr_len = sizeof(*src_addr);
	int bytes_received = recvfrom(sockfd, buffer, buffer_size, 0, (struct sockaddr *)src_addr, &addr_len);
	if (bytes_received < 0) {
		printf("recvfrom failed or timed out\n");
		exit(1);
	}

	return bytes_received;
}

void process_reply(char *recvbuf, int bytyes_received, struct sockaddr_in *from_addr, struct timeval *tv_start, struct timeval *tv_end) {
	struct ip *ip_header = (struct ip *)recvbuf;
	int ip_header_len = ip_header->ip_hl * 4;
	struct icmp *icmp_reply = (struct icmp *)(recvbuf + ip_header_len);

	// 1. Get IHL (Internet Header Length)
	// IHL is located in the lower 4 bits of the first byte (0th index)
	// 0x0F is the bit mask 00001111
	uint8_t ihl = recvbuf[0] & 0x0F;
	int ip_len = ihl * 4;

	// 2. Get TTL (Time To Live)
	// TTL is located at the 9th byte (8th index)
	uint8_t ttl = recvbuf[8];

	struct in_addr src, dest;

	// Copy 4 bytes, starting with the 12th, into the structure
	memcpy(&src, recvbuf + 12, 4);  // Source IP address
	memcpy(&dest, recvbuf + 16, 4); // Destination IP address

	printf("TTL: %d\n", ttl);
	printf("Src: %s\n", inet_ntoa(src));
	printf("Dst: %s\n", inet_ntoa(dest));

	//ICMP
	//in 9th byte (9th index) is the protocol
	if (recvbuf[9] == 1) { //1 is ICMP
		uint8_t *icmp_pointer = (uint8_t *)recvbuf + ip_len;

		// Type is the 0th byte of the ICMP header
		uint8_t type = icmp_pointer[0];
		// Code is the 1st byte of the ICMP header
		uint8_t code = icmp_pointer[1];

		printf("ICMP Type: %d, Code: %d\n", type, code);
	}

	if (icmp_reply->icmp_type == ICMP_ECHOREPLY && ntohs(icmp_reply->icmp_id) == (getpid() & 0xFFFF)) {
		rx_count++;

		char ip_str[INET_ADDRSTRLEN];
		inet_ntop(AF_INET, &(from_addr->sin_addr), ip_str, INET_ADDRSTRLEN);
		char *hostname = reverse_dns_lookup(ip_str);

		double rtt = (tv_end->tv_sec - tv_start->tv_sec) * 1000.0 + (tv_end->tv_usec - tv_start->tv_usec) / 1000.0;
		printf("PONG: received %d bytes from %s %s: icmp_seq=%d ttl=%d, round-trip time %.2f ms\n",
				bytyes_received - ip_header_len,
				hostname ? hostname : ip_str,
				ip_str,
				ntohs(icmp_reply->icmp_seq),
				ip_header->ip_ttl,
				rtt);
	}
}

int ping_loop(int sockfd, struct sockaddr_in *dest_addr, int data_len, int count) {
	int packet_size = sizeof(struct icmphdr) + data_len;
	char send_buffer[packet_size];
	char recv_buffer[1024];
	struct sockaddr_in from_addr;
	struct timeval tv_start, tv_end;
	int bytes;
	int iterations = 1;

	while (iterations <= count || count == 0) {
		memset(send_buffer, 0, packet_size);
		prep_packet(send_buffer, tx_count++, data_len);
		gettimeofday(&tv_start, NULL);
		bytes = sent_packet(sockfd, dest_addr, send_buffer, packet_size);
		if (bytes < 0) {
			printf("sendto error\n");
			return -1;
		}

		bytes = receive_packet(sockfd, recv_buffer, sizeof(recv_buffer), &from_addr);
		gettimeofday(&tv_end, NULL);
		if (bytes > 0) {
			process_reply(recv_buffer, bytes, &from_addr, &tv_start, &tv_end);
		}
		
		if (count == 0) {
			iterations = 1;
		} else {
			iterations++;
		}

		sleep(1);
	}
	
	return 0;
}

void cleanup() {
	printf("\n--------Ping statistics--------\n");
	
	float loss = 0.0;
	if (tx_count > 0) {
		loss = ((float)(tx_count - rx_count) / tx_count) * 100.0;
	}

	printf("%d packets transmitted, %d packets received, %.2f%% packet loss\n", tx_count, rx_count, loss);

	exit(0);
}