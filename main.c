#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>

void *threadHandler(void *arg)
{
    //(int *) type casting void* to int*.  *(int *)arg brings the int in that memory adderess
    int client_fd = *(int *)arg;
    free(arg);
    char buffer[4096];
    // ssize_t is signed size type. recv will return byte count. -1 so that there is space for '\0'
    ssize_t bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);

    if (bytes <= 0)
    {
        close(client_fd);
        return NULL; // client disconnected or error
    }

    // null byte. to indicate ending. safe to print as a string
    buffer[bytes] = '\0';

    // find the first line
    char *end = strstr(buffer, "\r\n");

    if (end == NULL)
    {
        close(client_fd);
        return NULL;
    }
    // length of the first line. buffer is a pointer to the start of the string. and end is a pointe
    // to the end of the first line
    int line_len = end - buffer;

    char line[2024];

    memcpy(line, buffer, line_len);
    line[line_len] = '\0';

    char method[8];
    char path[256];

    sscanf(line, "%7s %255s", method, path);

    // send a response
    const char *response = "HTTP/1.1 200 OK\r\n\r\n";
    send(client_fd, response, strlen(response), 0);
    close(client_fd);
    return NULL;
}

int main()
{
    // Disable output buffering
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    // You can use print statements as follows for debugging, they'll be visible when running tests.
    printf("Logs from your program will appear here!\n");

    // TODO: Uncomment the code below to pass the first stage

    int server_fd;

    socklen_t client_addr_len;

    // struct socketaddr_in is type and client_addr is name
    struct sockaddr_in client_addr;
    // socket(address_family(ipv4) , socket_type(tcp) , default for this type and address_family(0))
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1)
    {
        printf("Socket creation failed: %s...\n", strerror(errno));
        return 1;
    }

    // // Since the tester restarts your program quite often, setting SO_REUSEADDR
    // // ensures that we don't run into 'Address already in use' errors
    int reuse = 1;
    // says that this port can be reused
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        printf("SO_REUSEADDR failed: %s \n", strerror(errno));
        return 1;
    }

    struct sockaddr_in serv_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(4221),
        .sin_addr = {htonl(INADDR_ANY)},
    };

    // binds this socket to this address. (struct sockaddr *) type casting sockaddr_in to sockaddr
    // because bind takes generic sockaddr type
    if (bind(server_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0)
    {
        printf("Bind failed: %s \n", strerror(errno));
        return 1;
    }

    int connection_backlog = 5;
    if (listen(server_fd, connection_backlog) != 0)
    {
        printf("Listen failed: %s \n", strerror(errno));
        return 1;
    }

    printf("Waiting for a client to connect...\n");
    client_addr_len = sizeof(client_addr);

    while (1)
    {
        // accept returns a file descriptor of a socket assigned to the client
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_fd < 0)
        {
            perror("accept failed");
            continue;
        }
        printf("Client connected\n");

        int *fd_ptr = malloc(sizeof(int));
        // using pointer pthread_create takes a pointer to the arg
        *fd_ptr = client_fd;

        pthread_t thread;
        pthread_create(&thread, NULL, handle_client, fd_ptr);
        pthread_detach(thread);
    }

    close(server_fd);

    return 0;
}
