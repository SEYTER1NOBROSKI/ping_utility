#include <netinet/ip_icmp.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

char *reverse_dns_lookup(char *ip_address) {

	char buf[NI_MAXHOST];
	int s;

	strcpy(buf, ip_address);

	struct sockaddr_storage ss;
	struct sockaddr_in *sa4 = (struct sockaddr_in *)&ss;
	struct sockaddr_in6 *sa6 = (struct sockaddr_in6 *)&ss;

	memset(&ss, 0, sizeof(ss));

	if (inet_pton(AF_INET, buf, &sa4->sin_addr) == 1) {
		sa4->sin_family = AF_INET;
	} else if (inet_pton(AF_INET6, buf, &sa6->sin6_addr) == 1) {
		sa6->sin6_family = AF_INET6;
	} else {
		fprintf(stderr, "Invalid IP address format!\n");
		return NULL;
	}

	s = getnameinfo((struct sockaddr *)&ss, sizeof(ss), buf, sizeof(buf), NULL, 0, NI_NAMEREQD);

	if (s != 0) {
	 	fprintf(stderr, "getnameinfo error: %s\n", gai_strerror(s));
		return NULL;
	} 
	//else {
	// 	printf("Hostname: %s\n", buf);
	// }
	char *ptr = buf;

	return ptr;
}

int dns_lookup(char *hostname, char *ip_out, size_t max_len) {
	struct addrinfo hints;
	struct addrinfo* result, * rp;
	int status = -1;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	int s = getaddrinfo(hostname, NULL, &hints, &result);
	if (s != 0) {
		fprintf(stderr, "getaddrinfo error: %s\n", gai_strerror(s));
		return 1;
	}

	for (rp = result; rp != NULL; rp = rp->ai_next) {
		void *addr;

		if (rp->ai_family == AF_INET) {
			struct sockaddr_in *ipv4 = (struct sockaddr_in *)rp->ai_addr;
			addr = &(ipv4->sin_addr);

			inet_ntop(rp->ai_family, addr, ip_out, max_len);
			status = 0;
			break;
		}
	}
	
	freeaddrinfo(result);
	return status;
}