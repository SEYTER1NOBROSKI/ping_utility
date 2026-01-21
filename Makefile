CC = gcc
CFLAGS = -I./include -Wall -Wextra

ping_utility: src/main.c src/dns_resolving.c src/send_receive.c src/icmp.c
	$(CC) $(CFLAGS) src/main.c src/dns_resolving.c src/send_receive.c src/icmp.c -o ping_utility

clean:
	rm -f ping_utility