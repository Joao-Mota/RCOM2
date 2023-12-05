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

    return 0;
}



int getIP(char *input, struct URL *url) {
    struct hostent *h;

    if (strncmp(input, "ftp://", 6) == 0) {
        input += 7;
    }

    if (strchr(input, '@') != NULL) {
        sscanf(input, "%[^:]:%[^@]@%[^/]/%s", url->user, url->password, url->host, url->path);
    } 
    
    printf("User : %s\n", url->user);
    printf("Password : %s\n", url->password);
    printf("Host name : %s\n", url->host);
    printf("Path : %s\n", url->path);
    printf("IP Address : %s\n", url->ip);
    
    if ((h = gethostbyname(url->host)) == NULL) {
        herror("gethostbyname()");
        exit(-1);
    }
    
    else {
    	strcpy(url->user, "anonymous");
    	strcpy(url->password, "");
        sscanf(input, "%[^/]/%s", url->host, url->path);
    }

    strcpy(url->ip, inet_ntoa(*((struct in_addr *) h->h_addr)));

    return 0;
}



int clientTCP(char *ip, int port) {
    int sockfd;
    struct sockaddr_in server_addr;
    char buf[] = "Mensagem de teste na travessia da pilha TCP/IP\n";
    size_t bytes;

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

    /*send a string to the server*/
    bytes = write(sockfd, buf, strlen(buf));
    if (bytes > 0)
        printf("Bytes escritos %ld\n", bytes);
    else {
        perror("write()");
        exit(-1);
    }

    if (close(sockfd)<0) {
        perror("close()");
        exit(-1);
    }
    return 0;
}
