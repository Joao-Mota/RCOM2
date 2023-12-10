#include "download.h"

int main(int argc, char *argv[]) {

    if (argc != 2) {
        printf("Usage: ./download ftp://[<user>:<password>@]<host>/<url-path>\n");
        exit(-1);
    } 

    struct URL url;
    memset(&url, 0, sizeof(url));
    if (getIP(argv[1], &url)) {
        printf("Error getting IP address\n");
        exit(-1);
    }   

    int socket = clientTCP(url.ip, FTP_PORT);
    
    if(socket < 0) {
    	printf("Socket to '%s:%d' failed\n", url.ip, FTP_PORT);
        exit(-1);
    }
    
    char buffer[1000]; 
    if(readResponse(socket, buffer) != 220) {
    	printf("Coundn't connect with the server.\n");
    	exit(-1);
    } else {
    	printf("Connection with server estabilished.\n");
    }
    
    if(connection(socket, url.user, url.password) != 230) {
    	printf("Authentication failed!\n");
    	exit(-1);
    } else {
    	printf("Authentication succeded!\n");
    }

    int port;
    char ip[50];
    if(passiveMode(socket, ip, &port) != 227) {
    	printf("Passive mode failed!\n");
    }    
    
    int socketB = clientTCP(ip, port);
    if(socketB < 0) {
    	printf("Socket to '%s:%d' failed\n", ip, port);
        exit(-1);
    }    

    if(request(socket, url.path) != 150) {
    	printf("Unknown resouce '%s' in '%s:%d'\n", url.path, ip, port);
        exit(-1);
    }
    
    if (getResource(socket, socketB, url.file) != 226) {
        printf("Error transfering file '%s' from '%s:%d'\n", url.file, ip, port);
        exit(-1);
    }

    if (closeConnection(socket, socketB) != 0) {
        printf("Error closing sockets\n");
        exit(-1);
    }

    return 0;
}



int getIP(char *input, struct URL *url) {

    if (strncmp(input, "ftp://", 6) == 0) {
        input += 6;
    }

    if (strchr(input, '@') != NULL) {
        sscanf(input, "%[^:]:%[^@]@%[^/]/%s", url->user, url->password, url->host, url->path);
    } 
    
    else {
    	strcpy(url->user, "anonymous");
    	strcpy(url->password, "");
        sscanf(input, "%[^/]/%s", url->host, url->path);
    }
    
    struct hostent *h;
    if ((h = gethostbyname(url->host)) == NULL) {
        herror("gethostbyname()");
        exit(-1);
    }
    
    strcpy(url->ip, inet_ntoa(*((struct in_addr *) h->h_addr)));
    
    printf("User : %s\n", url->user);
    printf("Password : %s\n", url->password);
    printf("Host name : %s\n", url->host);
    printf("Path : %s\n", url->path);
    printf("IP Address : %s\n", url->ip);

    return 0;
}



int clientTCP(char *ip, int port) {

    int sockfd;
    struct sockaddr_in server_addr;

    /*server address handling*/
    bzero((char *) &server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);    /*32 bit Internet address network byte ordered*/
    server_addr.sin_port = htons(port);        /*server TCP port must be network byte ordered */

    /*open a TCP socket*/
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        exit(-1);
    }

    /*connect to the server*/
    if (connect(sockfd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
        perror("connect()");
        exit(-1);
    }

    return 0;
}



int readResponse(const int socket, char* buffer) {

    char byte;
    int index = 0, responseCode;
    ResponseState state = START;
    memset(buffer, 0, 1000);

    while (state != END) {
        
        read(socket, &byte, 1);
        switch (state) {
            case START:
                if (byte == ' ') state = SINGLE;
                else if (byte == '-') state = MULTIPLE;
                else if (byte == '\n') state = END;
                else buffer[index++] = byte;
                break;
            case SINGLE:
                if (byte == '\n') state = END;
                else buffer[index++] = byte;
                break;
            case MULTIPLE:
                if (byte == '\n') {
                    memset(buffer, 0, 1000);
                    state = START;
                    index = 0;
                }
                else buffer[index++] = byte;
                break;
            case END:
                break;
            default:
                break;
        }
    }
    
    sscanf(buffer, "%d", &responseCode);
    return responseCode;
}



int connection(const int socket, const char* user, const char* pass) {
   
    char userCommand[5+strlen(user)+1]; sprintf(userCommand, "user %s\n", user);
    char passCommand[5+strlen(pass)+1]; sprintf(passCommand, "pass %s\n", pass);
    char answer[50];
    
    write(socket, userCommand, strlen(userCommand));
    if (readResponse(socket, answer) != 331) {
        printf("Unknown user '%s'. Abort.\n", user);
        exit(-1);
    }

    write(socket, passCommand, strlen(passCommand));
    
    return readResponse(socket, answer);
}



int passiveMode(const int socket, char *ip, int *port) {

    char responseCode[50];
    int ip1, ip2, ip3, ip4, port1, port2;
    write(socket, "pasv\n", 5);
    if (readResponse(socket, responseCode) != 227) {
    	printf("Error entering passive mode.\n");
    	exit(-1);
    }
    
    sscanf(responseCode, "%*[^(](%d,%d,%d,%d,%d,%d)%*[^\n$)]", &ip1, &ip2, &ip3, &ip4, &port1, &port2);
    *port = port1 * 256 + port2;
    sprintf(ip, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);    
    
    printf("Entered passive mode. Content address is %s:%d.\n", ip, *port);
    
    return 227;
}



int request(const int socket, char *resource) {

    char fileCommand[5+strlen(resource)+1], answer[50];
    sprintf(fileCommand, "retr %s\n", resource);
    write(socket, fileCommand, sizeof(fileCommand));
    
    return readResponse(socket, answer);
}



int getResource(const int socket, const int socketB, char *filename) {

    FILE *fd = fopen(filename, "wb");
    if (fd == NULL) {
        printf("Error opening or creating file '%s'\n", filename);
        exit(-1);
    }

    char buffer[50];
    int bytes;
    do {
        bytes = read(socketB, buffer, 50);
        if (fwrite(buffer, bytes, 1, fd) < 0) return -1;
    } while (bytes);
    fclose(fd);

    return readResponse(socket, buffer);
}



int closeConnection(const int socket, const int socketB) {
    
    char answer[50];
    write(socket, "quit\n", 5);
    if(readResponse(socket, answer) != 221) return -1;
    
    return close(socket) || close(socketB);
}
