#include "./download.h"

int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Usage: ./download ftp://[<user>:<password>@]<host>/<url-path>\n");
        exit(-1);
    } 

    struct URL url;
    memset(&url, 0, sizeof(url));
    if (parseURL(argv[1], &url) != 0) {
        printf("Parse error. Usage: ./download ftp://[<user>:<password>@]<host>/<url-path>\n");
        exit(-1);
    }
    
    int socket = createSocket(url.ip, 21);

    if (socket < 0) {
        printf("Socket to '%s' failed\n", url.ip);
        exit(-1);
    }

    char buffer[100];
    if (readResponse(socket, buffer) != 220) {
        printf("Socket to port %d failed\n", 21);
        exit(-1);
    }
    
    login(socket, url.user, url.password);
    
    int port;
    char ip[100];
    if (passiveMode(socket, ip, &port) != 227) {
        printf("Passive mode failed\n");
        exit(-1);
    }

    int socketB = createSocket(ip, port);
    if (socketB < 0) {
        printf("Socket to '%s:%d' failed\n", ip, port);
        exit(-1);
    }

    if (requestFile(socket, url.path) != 150) {
        printf("Unknown resouce '%s' in '%s:%d'\n", url.path, ip, port);
        exit(-1);
    }

    if (getFile(socket, socketB, url.file) != 226) {
        printf("Error transfering file '%s' from '%s:%d'\n", url.file, ip, port);
        exit(-1);
    }

    if (closeConnection(socket, socketB) != 0) {
        printf("Sockets close error\n");
        exit(-1);
    }

    return 0;
}



int parseURL(char *input, struct URL *url) {

    if (strncmp(input, "ftp://", 6) == 0) {input += 6;}

    // If user and password are specified
    if (strchr(input, '@') != NULL) {
        sscanf(input, "%[^:]:%[^@]@%[^/]/%s", url->user, url->password, url->host, url->path);
    } 
    
    // anonymous user mode
    else {
    	strcpy(url->user, "anonymous");
    	strcpy(url->password, "");
        sscanf(input, "%[^/]/%s", url->host, url->path);
    }

    sscanf(input, "%*[^/]//%*[^/]/%s", url->path);
    strcpy(url->file, strrchr(input, '/') + 1);

    // struct documenation in download.h
    struct hostent *h;
    if ((h = gethostbyname(url->host)) == NULL) {
        herror("gethostbyname()");
        exit(-1);
    }
    strcpy(url->ip, inet_ntoa(*((struct in_addr *) h->h_addr)));
    

    printf("User : %s\n", url->user);
    printf("Password : %s\n", url->password);
    printf("Host : %s\n", url->host);
    printf("Path : %s\n", url->path);
    printf("File : %s\n", url->file);
    printf("IP Address : %s\n", url->ip);

    return 0;
}



int createSocket(char *ip, int port) {

    int sockfd;
    struct sockaddr_in server_addr;

    // Server address handling
    bzero((char *) &server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);    /*32 bit Internet address network byte ordered*/
    server_addr.sin_port = htons(port);             /*server TCP port must be network byte ordered*/

    // Open a TCP socket
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        exit(-1);
    }

    // Connect to the server
    if (connect(sockfd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
        perror("connect()");
        exit(-1);
    }
    
    return sockfd;
}



int readResponse(const int socket, char* buffer) {

    int responseCode;
    char* buffer_backup = buffer;

    do {

        unsigned char byte = 0;

        while(byte != '\n'){
            read(socket, &byte, 1);
            *buffer = byte;
            buffer++;
        }

        buffer = buffer_backup;

    } while (buffer[3] == '-');

    sscanf(buffer, "%d", &responseCode);

    return responseCode;
}



void login(const int socket, const char* user, const char* pass) {

    char userCommand[5+strlen(user)+1]; 
    sprintf(userCommand, "user %s\n", user);

    char passCommand[5+strlen(pass)+1]; 
    sprintf(passCommand, "pass %s\n", pass);

    char buffer[100];
    
    write(socket, userCommand, strlen(userCommand));
    if (readResponse(socket, buffer) != 331) {
        printf("Login failed - User '%s' doesn't exist.\n", user);
        exit(-1);
    }

    write(socket, passCommand, strlen(passCommand));
    if (readResponse(socket, buffer) != 230) {
        printf("Login failed for user '%s' - Wrong password.\n", user);
        exit(-1);
    }
}



int passiveMode(const int socket, char *ip, int *port) {

    char buffer[100];
    int ip1, ip2, ip3, ip4, port1, port2;
    write(socket, "pasv\n", 5);
    if (readResponse(socket, buffer) != 227) return -1;

    // buffer = 227 Entering Passive Mode (192,168,109,136,186,218).
    sscanf(buffer, "%*[^(](%d,%d,%d,%d,%d,%d)%*[^\n$)]", &ip1, &ip2, &ip3, &ip4, &port1, &port2);
    *port = port1 * 256 + port2;
    sprintf(ip, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);

    return 227;
}



int requestFile(const int socket, char *file) {

    char fileCommand[5+strlen(file)+1];
    char buffer[100];

    sprintf(fileCommand, "retr %s\n", file);
    write(socket, fileCommand, sizeof(fileCommand));

    return readResponse(socket, buffer);
}



int getFile(const int socket, const int socketB, char *filename) {

    FILE *fd = fopen(filename, "wb");
    if (fd == NULL) {
        printf("Error opening or creating file '%s'\n", filename);
        exit(-1);
    }

    char buffer[100];
    int bytes;

    do {
        bytes = read(socketB, buffer, 100);
        if (fwrite(buffer, bytes, 1, fd) < 0) {
            exit(-1);
        }
    } while (bytes);

    fclose(fd);

    return readResponse(socket, buffer);
}



int closeConnection(const int socket, const int socketB) {
    
    char buffer[100];

    write(socket, "quit\n", 5);
    if(readResponse(socket, buffer) != 221) return -1;

    return close(socket) || close(socketB);
}
