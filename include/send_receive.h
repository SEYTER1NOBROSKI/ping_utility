int sent_packet(int sockfd, struct sockaddr_in *dest_addr, char *packet, int packet_size);

int receive_packet(int sockfd, char *buffer, int buffer_size, struct sockaddr_in *src_addr);

void process_reply(char *recvbuf, int bytyes_received, struct sockaddr_in *from_addr, struct timeval *tv_start, struct timeval *tv_end);

int ping_loop(int sockfd, struct sockaddr_in *dest_addr, int data_len, int count);

void cleanup();