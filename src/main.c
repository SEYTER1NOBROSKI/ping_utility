#include <netdb.h>
#include <stdio.h>
#include "../include/dns_resolving.h"

int main(int argc, char *argv[]) {

	char target_ip[INET6_ADDRSTRLEN];

	if (argc != 3) {
		fprintf(stderr, "Usage: %s <IP_ADDRESS> <HOSTNAME>\n", argv[0]);
		return 1;
	}

	//dns_lookup(argv[1]);
	printf("Hostname: %s\n", reverse_dns_lookup(argv[1]));

	if (dns_lookup(argv[2], target_ip, sizeof(target_ip)) == 0) {
		printf("IP you need: %s\n", target_ip);
	}

	return 0;
}