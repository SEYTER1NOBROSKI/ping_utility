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

	int data_len = atoi(argv[2]);
	int packet_size = sizeof(struct icmphdr) + data_len;
	int count = 0;
	int ttl = 0;
	
	// if (argc != 3) {
	// 	fprintf(stderr, "Usage: %s <IP_ADDRESS>/<HOSTNAME> <PACKET_SIZE> <COUNT>\n", argv[0]);
	// 	return 1;
	// }

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-c") == 0) {
			if (i + 1 < argc) {
				count = atoi(argv[i + 1]);
				i++; 
			} else {
				fprintf(stderr, "Error: Option -c requires an argument.\n");
				return 1;
			}
		} else if (strcmp(argv[i], "-t") == 0) {
			if (i + 1 < argc) {
				ttl = atoi(argv[i + 1]);
				i++; 
			} else {
				fprintf(stderr, "Error: Option -t requires an argument.\n");
				return 1;
			}
		}
	}

	int s = init_raw_socket(ttl);

	memset(&dest_addr, 0, sizeof(dest_addr));
	dest_addr.sin_family = AF_INET;

	signal(SIGINT, cleanup);

	if (inet_pton(AF_INET, argv[1], &dest_addr.sin_addr) == 1) {
		ping_loop(s, &dest_addr, packet_size, count);
	} else {
		char ip_str[INET_ADDRSTRLEN];
		dns_lookup(argv[1], ip_str, sizeof(ip_str));
		dest_addr.sin_addr.s_addr = inet_addr(ip_str);
		ping_loop(s, &dest_addr, packet_size, count);
	}
	
	close(s);
	return 0;
}