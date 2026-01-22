#include <stdlib.h>
#include <netdb.h>
#include <stdio.h>
#include <netinet/ip_icmp.h>
#include <unistd.h>
#include <string.h>
#include "../include/dns_resolving.h"
#include "../include/send_receive.h"
#include "../include/icmp.h"
#include <arpa/inet.h>
#include <sys/time.h>
#include <signal.h>

int main(int argc, char *argv[]) {

	struct sockaddr_in dest_addr;
	//struct sockaddr_in src_addr;
	//char target_ip[INET6_ADDRSTRLEN];

	int data_len = atoi(argv[2]);
	//int seq = 1;

	int packet_size = sizeof(struct icmphdr) + data_len;
	//char buffer[packet_size];

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <IP_ADDRESS>/<HOSTNAME> <PACKET_SIZE>\n", argv[0]);
		return 1;
	}

	int s = init_raw_socket();

	memset(&dest_addr, 0, sizeof(dest_addr));
	dest_addr.sin_family = AF_INET;

	signal(SIGINT, cleanup);

	if (inet_pton(AF_INET, argv[1], &dest_addr.sin_addr) == 1) {
		// printf("Invalid IP address: %s\n", argv[1]);
		// close(s);
		// return 1;
		ping_loop(s, &dest_addr, packet_size);
	} else {
		char ip_str[INET_ADDRSTRLEN];
		dns_lookup(argv[1], ip_str, sizeof(ip_str));
		dest_addr.sin_addr.s_addr = inet_addr(ip_str);
		ping_loop(s, &dest_addr, packet_size);
	}
	//prep_packet(buffer, seq, data_len);

	//struct timeval start, end;
	//gettimeofday(&start, NULL);
	//dns_lookup(argv[1]);
	// printf("Hostname: %s\n", reverse_dns_lookup(argv[1]));

	// if (dns_lookup(argv[2], target_ip, sizeof(target_ip)) == 0) {
	// 	printf("IP you need: %s\n", target_ip);
	// }
	//sent_packet(s, &dest_addr, buffer, packet_size);

	//char recv_buffer[data_len + sizeof(struct icmphdr) + sizeof(struct ip)];
	//int received_bytes = receive_packet(s, recv_buffer, sizeof(recv_buffer), &src_addr);

	// if (received_bytes > 0) {
	//  	gettimeofday(&end, NULL);
	//  	process_reply(recv_buffer, received_bytes, &src_addr,&start, &end);
	// }

	//ping_loop(s, &dest_addr, packet_size);
	
	close(s);
	return 0;
}