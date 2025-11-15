
#include "threadpool.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/fcntl.h>
#include <netinet/in.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <netdb.h>
#include <ctype.h>
#include <arpa/inet.h>

char *get_mime_type(char *name) { //get file type
    char *ext = strrchr(name, '.');
    if (!ext) return NULL;
    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) return "text/html";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".gif") == 0) return "image/gif";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".au") == 0) return "audio/basic";
    if (strcmp(ext, ".wav") == 0) return "audio/wav";
    if (strcmp(ext, ".avi") == 0) return "video/x-msvideo";
    if (strcmp(ext, ".mpeg") == 0 || strcmp(ext, ".mpg") == 0) return "video/mpeg";
    if (strcmp(ext, ".mp3") == 0) return "audio/mpeg";
    return NULL;
}

void reterr(int num , int clinm) { // send error responce
    char msg[255];
    if (num == 400) {
        strcpy(msg, "HTTP/1.0 400 Bad Request\r\nContent-Type: text/html\r\nContent-Length: 113\r\nConnection: close\r\n\r\n<HTML><HEAD><TITLE>400 Bad Request</TITLE></HEAD>\r\n<BODY><H4>400 Bad request</H4>\r\nBad Request.\r\n</BODY></HTML>\r\n");
    }
    else if (num == 403) {
        strcpy(msg, "HTTP/1.0 403 Forbidden\r\nContent-Type: text/html\r\nContent-Length: 111\r\nConnection: close\r\n\r\n<HTML><HEAD><TITLE>403 Forbidden</TITLE></HEAD>\r\n<BODY><H4>403 Forbidden</H4>\r\nAccess denied.\r\n</BODY></HTML>\r\n");
    }
    else if (num == 404) {
        strcpy(msg, "HTTP/1.0 404 Not Found\r\nContent-Type: text/html\r\nContent-Length: 112\r\nConnection: close\r\n\r\n<HTML><HEAD><TITLE>404 Not Found</TITLE></HEAD>\r\n<BODY><H4>404 Not Found</H4>\r\nFile not found.\r\n</BODY></HTML>\r\n");
    }
    else if (num == 500) {
        strcpy(msg, "HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/html\nContent-Length: 144\r\nConnection: close\r\n\r\n<HTML><HEAD><TITLE>500 Internal Server Error</TITLE></HEAD>\r\n<BODY><H4>500 Internal Server Error</H4>\r\nBSome server side error.\r\n</BODY></HTML>\r\n");
    }
    else if (num == 501) {
        strcpy(msg, "HTTP/1.0 501 Not supported\r\nContent-Type: text/html\nContent-Length: 129\r\nConnection: close\r\n\r\n<HTML><HEAD><TITLE>501 Not supported</TITLE></HEAD>\r\n<BODY><H4>501 Not supported</H4>\r\nMethod is not supported.\r\n</BODY></HTML>\r\n");
    }
    write(clinm, msg, strlen(msg));
    printf("\n Total response bytes: %ld\n",strlen(msg));
}

int cmp2bin(int frstip , int secip , int bits) { // compare two numbers in binary
    int a[8] = {0};
    int b[8] = {0};
    int i;
    int l;
    
    for(i=0;frstip>0;i++) {
        a[i]=frstip%2;
        frstip=frstip/2;
    }
    for(l=0;secip>0;l++) {
        b[l]=secip%2;
        secip=secip/2;
    }
    for (int ck = 7 ; ck >= 8 - bits ; ck--) {
        if (a[ck] != b[ck]) {
            return 1;
        }
    }
    
    return 0;
}

int filt(int filtfil , int clifd , struct sockaddr_in clisock) { // check for filter match
    
    lseek(filtfil , 0 , SEEK_SET);
    char buff[10000];
    memset(buff, '\0' , 10000);
    int msksz = 0;
    char * msk;
    struct hostent *nslok;
    char * cliip;
    char * hstip;
    char par11[4];
    char par12[4];
    char par21[4];
    char par22[4];
    char par31[4];
    char par32[4];
    char par41[4];
    char par42[4];
    int poin = 0;
    
    cliip = (char*) malloc(sizeof(char)*strlen(inet_ntoa(clisock.sin_addr)));
    strcpy(cliip , inet_ntoa(clisock.sin_addr));
    
    if (read(filtfil, buff , 10000) == -1) {
        reterr(500 , clifd);
        free(cliip);
        return -1;
    }
    
    char * ips = strtok(buff , "\r\n");
    while (ips != NULL) {
        if (isdigit(ips[0]) == 1) {
            msksz = 0;
            poin = 0;
            while (ips[msksz] != '/') {
                msksz++;
            }
            msk = (char*) malloc(sizeof(char) * (strlen(ips)-msksz));
            strncpy(msk, ips+(msksz+1), (strlen(ips)-msksz)-1);
            msk[(strlen(ips)-msksz)-1] = '\0';
            
            memset(par11, '\0' , 4);
            memset(par21, '\0' , 4);
            memset(par31, '\0' , 4);
            memset(par41, '\0' , 4);
            memset(par12, '\0' , 4);
            memset(par22, '\0' , 4);
            memset(par32, '\0' , 4);
            memset(par42, '\0' , 4);
            
            for(int mov = 0 , indlst = 0 ; mov < msksz ; mov++) {
                if (poin == 0 && ips[mov] != '.') {
                    par11[indlst] = ips[mov];
                    indlst++;
                }
                else if (poin == 1 && ips[mov] != '.') {
                    par21[indlst] = ips[mov];
                    indlst++;
                }
                else if (poin == 2 && ips[mov] != '.') {
                    par31[indlst] = ips[mov];
                    indlst++;

                }
                else if (poin == 3 && ips[mov] != '.') {
                    par41[indlst] = ips[mov];
                    indlst++;
                }
                else {
                    indlst = 0;
                    poin++;
                    indlst = 0;
                }
            }
            
            poin = 0;
            for(int mov = 0 , indlst = 0 ; mov < strlen(cliip) ; mov++) {
                if (poin == 0 && cliip[mov] != '.') {
                    par12[indlst] = cliip[mov];
                    indlst++;
                }
                else if (poin == 1 && cliip[mov] != '.') {
                    par22[indlst] = cliip[mov];
                    indlst++;
                }
                else if (poin == 2 && cliip[mov] != '.') {
                    par32[indlst] = cliip[mov];
                    indlst++;

                }
                else if (poin == 3 && cliip[mov] != '.') {
                    par42[indlst] = cliip[mov];
                    indlst++;
                }
                else {
                    indlst = 0;
                    poin++;
                    indlst = 0;
                }
            }
            poin = 0;
            for (int i = atoi(msk) ; i > 0 ;) {
                if (i > 8 && poin == 0) {
                    if (cmp2bin(atoi(par11) , atoi(par12) , 8) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i -= 8;
                }
                else if (i <= 8) {
                    if (cmp2bin(atoi(par11) , atoi(par12) , i) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i = 0;
                }
                else if (i > 8 && poin == 1) {
                    if (cmp2bin(atoi(par21) , atoi(par22) , 8) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i -= 8;
                }
                else if (i <= 8) {
                    if (cmp2bin(atoi(par11) , atoi(par12) , i) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i = 0;
                }
                else if (i > 8 && poin == 2) {
                    if (cmp2bin(atoi(par31) , atoi(par32) , 8) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i -= 8;
                }
                else if (i <= 8) {
                    if (cmp2bin(atoi(par11) , atoi(par12) , i) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i = 0;
                }
                else if (i > 8 && poin == 3) {
                    if (cmp2bin(atoi(par41) , atoi(par42) , 8) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i -= 8;
                }
                else if (i <= 8) {
                    if (cmp2bin(atoi(par11) , atoi(par12) , i) == 0) {
                        free(msk);
                        free(cliip);
                        return -1;
                    }
                    i = 0;
                }
                
            }
            free(msk);
        }
        else {
            nslok = gethostbyname(ips);
            if (nslok == NULL) {
                reterr(500 , clifd);
                exit(1);
            }
            hstip = (char*) malloc(sizeof(char)*strlen(inet_ntoa(*(struct in_addr*) nslok->h_addr)));
            strcpy(hstip , inet_ntoa(*(struct in_addr*) nslok->h_addr));
            if(strcmp(hstip , cliip) == 0) {
                reterr(403 , clifd);
                free(cliip);
                free(hstip);
                return -1;
            }
            free(hstip);
        }
        ips = strtok(NULL , "\r\n");
    }
    free(cliip);
    return 0;
}


int gtfil(int filtfil , int clifd , char * hst , char * path) {
    
    if (strcmp(path, "/") == 0) {
        path[0] = '\0';
    }
    
    int lstsiz = 0;
    int fptr = 0;
    char * thpath = (char *) malloc((sizeof(char)*strlen(hst)+strlen(path)) + 4);
    memset(thpath, '\0', (sizeof(char)*strlen(hst)+strlen(path)) + 4);
    strcat(thpath, "./");
    strcat(thpath, hst);
    strcat(thpath, "/");
    strcat(thpath, path);
    thpath[strlen(hst)+strlen(path) + 3] = '\0';

    if (path[0] == '\0') {
        strcat(thpath, "index.html");
        lstsiz = 10;
    }
    // try to open file
    if ((fptr = open(thpath,O_RDONLY)) != -1){
        
        struct stat stbuf;
        stat( thpath, &stbuf);
        char * str = (char*) malloc(sizeof(char)* (34 + (stbuf.st_size)));

        sprintf(str , "HTTP/1.0 200 OK\nContent-Length: %ld\nContent-type: %s\nConnection: close\r\n\r\n", stbuf.st_size,get_mime_type(thpath));
        strcat(str, "\0");
        write(clifd , str , strlen(str));
        int byts = strlen(str);
        unsigned char unbuf[200];
        // read from local system
        int rc;
        while(1){
            memset(unbuf, '0', 200);
            rc = read(fptr, unbuf , 200);
            if(rc > 0){
                byts += rc;
                write(clifd , unbuf , rc);
            }
            else if (rc == 0) {
                break;
            }
            else {
                reterr(500 , clifd);
                return 1;
            }
        }
        
        printf("File is given from local filesystem\n");
        printf("\n Total response bytes: %d\n",byts);
        free(str);
        free(thpath);
        return 0;

    }
    // file not found send request to server
    struct hostent *server;

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        reterr(500 , clifd);
        return 1;
    }
    
    
    struct sockaddr_in serv_addr;
    
    if (isdigit(hst[0]) == 0) {
        server = gethostbyname(hst);
        bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
        if (server == NULL) {
            reterr(404 , clifd);
            exit(EXIT_FAILURE);
        }
    }
    else {
        serv_addr.sin_addr.s_addr = inet_addr(hst);
    }
    

    char buff[200];
    
    serv_addr.sin_port = htons(80);
    serv_addr.sin_family = AF_INET;

    
    if (filt(filtfil , clifd , serv_addr) == -1) {
        return 1;
    }
    // connect to server
    int rc = connect(sockfd, (const struct sockaddr*)&serv_addr, sizeof(serv_addr));
    if (rc < 0){
        reterr(500 , clifd);
        return 1;
    }


    memset(buff, '\0', 200);
    sprintf(buff, "GET /%s HTTP/1.0\r\nHost: %s\nConnection: close\r\n\r\n",path,hst);

    write(sockfd, buff, 50+strlen(path)+strlen(hst));
    
    int lssiz = 1;

    while (lstsiz == 0 && strlen(thpath)-lssiz > 0 && thpath[strlen(thpath)-lssiz] != '/') {
        lstsiz++;
        lssiz++;
    }


    char * dirpth = (char *) malloc((sizeof(char))*(strlen(thpath) - lstsiz+1));
    // get path ready to create files
    strncpy(dirpth, thpath, strlen(thpath) - lstsiz);
    dirpth[strlen(thpath) - lstsiz] = '\0';
    struct stat st = {0};
    char fuldr[strlen(dirpth)];
    memset(fuldr, '\0' , strlen(dirpth));
    strcat(fuldr, "./");

    char*  dirs;

    int cachfd = -1;
    int savind = -1;

    unsigned char unbuf[200];

    int byts = 0;

    while(1){
        memset(unbuf, '0', 200);

        rc = read(sockfd, unbuf, 200);
        if (rc > 0) {

            if (((strncmp((char *)unbuf , "HTTP/1.1 200 OK" , 15) == 0) || (strncmp((char *)unbuf , "HTTP/1.0 200 OK" , 15) == 0)) && (savind == -1)) { // first read check to save
                savind = -2;
                dirs = strtok(dirpth, "/");
                dirs = strtok(NULL, "/");

                while (dirs != NULL) { // make directories
                    strcat(fuldr, dirs);
                    strcat(fuldr, "/");
                    if (stat(fuldr, &st) == -1) {
                        mkdir(fuldr, 0700);
                    }
                    dirs = strtok(NULL, "/");
                }
                free(dirs);

                cachfd = open(thpath , O_CREAT | O_RDWR , 0644); // open for cache file
                if (cachfd == -1) {
                    reterr(500 , clifd);
                    return 1;
                }
            }
            else if (savind == -1) { //if not changed lock state
                savind = -3;
            }
            if (savind == -2) { //search for file beginning to start saving from
                for (int i = 0 ; i + 3 < 200 ; i++) {
                    if (unbuf[i] == '\r') {
                        if (unbuf[i+1] == '\n') {
                            if (unbuf[i+2] == '\r') {
                                if (unbuf[i+3] == '\n') {
                                    savind = i + 4;
                                }
                            }
                        }
                    }
                }
            }

            if (savind != -1 && savind != -2 && savind != -3) { // save into file
                write(cachfd, unbuf+savind, rc-savind);
                savind = 0; // reset shift
            }
            byts += rc;
            write(clifd , unbuf , rc);
        }
        else if (rc == 0) { // end of stream
            printf("File is given from origin server\n");
            printf("\n Total response bytes: %d\n",byts);
            break;
        }
        else {
            reterr(500 , clifd);
            return 1;
        }
    }
    //free and close
    close(sockfd);
    close(clifd);
    free(thpath);
    free(dirpth);

    return 0;
    
}

int red(void* prm) { // read the request from the client

    char buf[200];
    char * req = NULL;
    int* fd = ((int*)prm);
    int thfd = fd[0];
    int thfl = fd[1];
    int reds = 1;
    int allsiz = 0;
    while (reds != 0) {
        
        if (req != NULL && strstr(req , "\r\n\r\n")) {
            break;
        }
        
        memset(buf, '\0' , 200);
        reds = read(thfd, buf, 200);
        allsiz += reds;
        
        
        if (req == NULL) {
            req = (char*) malloc(sizeof(char)*reds);
            if (req == NULL) {
                reterr(500 , thfd);
                return 1;
            }
            strcpy(req , buf);
        }
        else {
            req = realloc(req , allsiz);
            strcpy(req+(allsiz-reds) , buf);
        }
    }
    
    req = realloc(req , allsiz+1);
    req[allsiz+1] = '\0';

    if (reds == 0) {
        return 0;
    }
    printf("HTTP request =\n%s\nLEN = %ld\n", req, strlen(req));
    
    char *tok = strtok(req , "\n");
    char *hst = NULL;
    char *path = (char*) malloc(sizeof(char)*strlen(tok));
    
    strcpy(path, tok);
    
    while (tok != NULL) {
        if (strstr(tok , "Host") != NULL) {
            hst = (char*) malloc(sizeof(char)*strlen(tok));
            strcpy(hst , tok);
        }
        tok = strtok(NULL , "\n");
    }
    
    if (hst == NULL) {
        reterr(400 , thfd);
        close(thfd);
        return 1;
    }
    if (strstr(path,"GET") == NULL || (strstr(path,"HTTP/1.1") == NULL && strstr(path,"HTTP/1.0") == NULL)) {
        reterr(501 , thfd);
        return 1;
    }
    hst = strtok(hst , " ");
    
    hst = strtok(NULL , " ");
    hst[strlen(hst)-1] = '\0';
    path = strtok(path , " ");
    path = strtok(NULL , " ");
        
    gtfil(thfl , thfd , hst , path);
    
    close(fd[0]);
    free(req);
    return 0;
}

// the main function
int main(int argc, char * argv[]) {
    
    if (argc != 5) {
        printf("Usage: proxyServer <port> <pool-size> <max-number-of-request> <filter>\n");
        exit(1);
    }
    
    int mx = atoi(argv[3]);
    
    threadpool* thread_pool = create_threadpool(atoi(argv[2]));
    if(thread_pool == NULL){
        perror("error: malloc\n");
        exit(EXIT_FAILURE);
    }
    
    int fptr = open(argv[4],O_RDONLY);
    if (fptr < 0) {
        perror("error: opening filter\n");
        exit(EXIT_FAILURE);
    }
    
    struct sockaddr_in servaddr, nwcli;
       
        // socket create and verification
    int srvfd = socket(AF_INET, SOCK_STREAM, 0);
    if (srvfd == -1) {
        perror("error: socket\n");
        exit(0);
    }
    
    bzero(&servaddr, sizeof(servaddr));
    
    // assign IP, PORT
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(atoi(argv[1]));
    
    // Binding newly created socket to given IP and verification
    if ((bind(srvfd, (struct sockaddr*)&servaddr, sizeof(servaddr))) != 0) {
        perror("error: bind\n");
        exit(0);
    }
    
    // Now server is ready to listen and verification
    if ((listen(srvfd, 5)) != 0) {
        perror("error: Listen\n");
        exit(0);
    }
    
    socklen_t len = sizeof(nwcli);
    
    int connfd;
    
    
    int thmem = 0;
    int mem[2];
    mem[0] = thmem;
    mem[1] = fptr;
    
    while (mx > 0) {
        connfd = accept(srvfd, (struct sockaddr*) &nwcli, &len);
        if (connfd < 0) {
            perror("error: accept\n");
            exit(0);
        }
        
        mem[0] = connfd;
        if(filt(fptr , connfd , nwcli) == -1) {
            mx--;
            reterr(403 , connfd);
            close(connfd);
            continue;
        }
        
        dispatch(thread_pool , red , mem);

        mx--;
    }
        close(srvfd);
    
        destroy_threadpool(thread_pool);
    
    close(fptr);

    
    return 0;
}
