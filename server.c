#include <arpa/inet.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

#define BACKLOG 10
#define BUFLEN 256

// cast a socket_storage struct into either an IPv4 or IPv6 depending on it's sa_family.
void *get_in_addr(struct sockaddr *sa) {
	if (sa->sa_family == AF_INET) {
		return &(((struct sockaddr_in*)sa)->sin_addr);
	}
	return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

int main(void) {
	int s, rc, c, yes=1;

	struct addrinfo hints, *res;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	if ((rc = getaddrinfo(NULL, "2000", &hints, &res)) != 0) {
		fprintf(stderr, "gai error: %s\n", gai_strerror(rc));
		exit(1);
	}
	s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

	if ((rc = setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes))) == -1) {
		fprintf(stderr, "sockopt failure\n");
		exit(2);
	}

	if (bind(s, res->ai_addr, res->ai_addrlen) == -1) {
		close(s);
		perror("bind");
		exit(3);
	}
	freeaddrinfo(res);

	if (listen(s, BACKLOG) == -1) {
		perror("listen");
		exit(4);
	}

	char buffer[BUFLEN] = {};
	struct sockaddr_storage client;
	socklen_t client_size = sizeof(struct sockaddr_storage);
	while (1) {
		c = accept(s, (struct sockaddr*)&client, &client_size);
		if (c == -1) {
			perror("accept");
			continue;
		}

		inet_ntop(client.ss_family, get_in_addr((struct sockaddr*)&client), buffer, sizeof(buffer));
		printf("server: got connection from %s\n", buffer);

		if (!fork()) {
			close(s);

			char message[] = "HELLO\n";
			if (send(c, message, sizeof(message), 0) == -1) perror("send");
			close(c);

			exit(0);	
		}
		close(c);
	}
	
	return 0;
}
