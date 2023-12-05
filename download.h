#include <stdio.h>
#include <netdb.h>

#define FTP_PORT    21

struct hostent {
    char *h_name;    // Official name of the host.
    char **h_aliases;    // A NULL-terminated array of alternate names for the host.
    int h_addrtype;    // The type of address being returned; usually AF_INET.
    int h_length;    // The length of the address in bytes.
    char **h_addr_list;    // A zero-terminated array of network addresses for the host.
    // Host addresses are in Network Byte Order.
};


struct URL {
    char host[500];      // 'ftp.up.pt'
    char resource[500];  // 'parrot/misc/canary/warrant-canary-0.txt'
    char file[500];      // 'warrant-canary-0.txt'
    char user[500];      // 'username'
    char password[500];  // 'password'
    char ip[500];        // 193.137.29.15
};

int getIP(char *input, struct URL *url);

int clientTCP(char *ip, int port);
