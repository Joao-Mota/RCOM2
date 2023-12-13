#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <netdb.h>
#include <unistd.h>
#include <string.h>
#include <termios.h>


struct URL {
    char user[100];      // 'username'
    char password[100];  // 'password'
    char host[100];      // 'netlab1.fe.up.pt'
    char path[100];      // '/pub/parrot/iso/testing/Parrot-architect-5.3_amd64.iso'
    char file[100];      // 'Parrot-architect-5.3_amd64.iso'
    char ip[100];        // 193.137.29.15
};

/*
    Struct hostent (host entry) with its terms documented

    struct hostent {
        char *h_name;    // Official name of the host.
        char **h_aliases;    // A NULL-terminated array of alternate names for the host.
        int h_addrtype;    // The type of address being returned; usually AF_INET.
        int h_length;    // The length of the address in bytes.
        char **h_addr_list;    // A zero-terminated array of network addresses for the host.
        // Host addresses are in Network Byte Order.
    };

    #define h_addr h_addr_list[0]	The first address in h_addr_list.
*/


// Transforms user input in URL struct parameters
int parseURL(char *input, struct URL *url);

// Create socket file descriptor based on given server ip and port and connects to the server
int createSocket(char *ip, int port);

// Authenticates user in server
void login(const int socket, const char *user, const char *pass);

// Read server response
int readResponse(const int socket, char *buffer);

// Enter in passive mode
int passiveMode(const int socket, char* ip, int *port);

// Request file from server
int requestFile(const int socket, char *resource);

// Get file from server and download it in current directory
int getFile(const int socket, const int socketB, char *filename);

// Closes the server connection and the socket itself
int closeConnection(const int socket, const int socketB);
