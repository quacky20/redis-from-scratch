#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <assert.h>
#include <errno.h>

using namespace std;

const size_t k_max_msg = 4096;

static int32_t read_full(int fd, char *buf, size_t n){
    while(n > 0){
        ssize_t rv = read(fd, buf, n);
        if (rv <= 0){
            return -1;
        }
        assert((size_t)rv <=  n);
        n -= (size_t)rv;
        buf += rv;
    }
    return 0;
}

static int32_t write_all(int fd, const char *buf, size_t n){
    while (n > 0){
        ssize_t rv = write(fd, buf, n);
        if (rv <= 0){
            return -1;
        }
        assert((size_t)rv <= n);
        n -= (size_t)rv;
        buf += rv;
    }
    return 0;
}

static uint32_t query(int fd, const char *text){
    uint32_t len = (uint32_t)strlen(text);
    if (len > k_max_msg){
        return -1;
    }

    char wbuf[4 + k_max_msg];
    memcpy(wbuf, &len, 4);
    memcpy(&wbuf[4], text, len);
    if (uint32_t err = write_all(fd, wbuf, 4 + len)){
        return err;
    }

    char rbuf[4 + k_max_msg];
    errno = 0;
    int32_t err = read_full(fd, rbuf, 4);
    if (err){
        perror(errno == 0 ? "EOF" : "read() error");
        return err;
    }
    memcpy(&len, rbuf, 4);
    if (len > k_max_msg){
        perror("too long");
        return err;
    }
    err = read_full(fd, &rbuf[4], len);
    if (err){
        perror("read() error");
        return err;
    }
    printf("server says: %.*s\n", len, &rbuf[4]);
    return 0;
}

int main(){
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0){
        perror("socket()");
    }

    struct sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = ntohs(1234);
    addr.sin_addr.s_addr = ntohl(INADDR_LOOPBACK);
    int rv = connect(fd, (const struct sockaddr *)&addr, sizeof(addr));
    if (rv){
        perror("connect()");
    }

    // char msg[] = "hello";
    // write(fd, msg, strlen(msg));

    // char rbuf[64] = "hello";
    // ssize_t n = read(fd, rbuf, sizeof(rbuf) - 1);
    // if (n < 0){
    //     perror("read()");
    // }
    // printf("Server says: %s\n", rbuf);
    // close(fd);

    int err = query(fd, "hello1");
    if (err){
        goto L_DONE;
    }
    err = query(fd, "hello2");
    if (err){
        goto L_DONE;
    }
    err = query(fd, "hello3");
    if (err){
        goto L_DONE;
    }

    L_DONE:
        close(fd);
        return 0;
}