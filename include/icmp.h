unsigned short checksum(void *b, int len);

int init_raw_socket();

void prep_packet(char *buffer, int seq, int data_len);