#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define TRIANGLE 10
#define SIZE 128


#define ERR(source) \
(fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), perror(source), kill(0, SIGKILL), exit(EXIT_FAILURE))

void msleep(unsigned int milisec) {
    time_t sec = (int) (milisec / 1000);
    milisec = milisec - (sec * 1000);
    struct timespec req = {0};
    req.tv_sec = sec;
    req.tv_nsec = milisec * 1000000L;
    if (nanosleep(&req, &req))
        ERR("nanosleep");
}

ssize_t readline(int fd, char *buf, size_t max_len) {
    size_t total = 0;
    char c;
    while (total < max_len - 1) {
        ssize_t n = read(fd, &c, 1);
        if (n == 0) return total;
        if (n < 0) return -1;

        if (c == '\n') break;
        buf[total++] = c;
    }
    buf[total] = '\0';
    return total;
}

void work(int readfrom, int writeto, int starting, unsigned int seed) {

    pid_t pid = getpid();
    printf("<%d> created\n", pid);
    char buffer[SIZE];
    if (starting) {
        sprintf(buffer, "%d\n", starting);
        write(writeto, buffer, strlen(buffer));
    }
    while (readline(readfrom, buffer, sizeof buffer) > 0) {
        // msleep(300);
        starting = atoi(buffer);
        printf("<%d> got  %d\n", pid, starting);
        if (starting == 0) {
            close(writeto);
            close(readfrom);
            return;
        }
        int add = (rand_r(&seed)%21)-10;
        starting += add;
        sprintf(buffer, "%d\n", starting);
        write(writeto, buffer, strlen(buffer));
    }
}


int main(void) {
    srand(time(NULL));
    unsigned int seeds[TRIANGLE];
    int pipes[TRIANGLE][2];
    for (int i = 0; i < TRIANGLE; i++) {
        seeds[i] = rand();
        pipe(pipes[i]);
    }

    for (int i = 0; i < TRIANGLE - 1; i++) {
        switch (fork()) {
            case 0:
                for (int j = 0; j < TRIANGLE; j++) {
                    if (j!=i) {
                    close(pipes[j][0]);
                    }
                    if (j!=i+1) {
                    close(pipes[j][1]);
                    }
                }
                close(pipes[TRIANGLE - 1][0]);
                close(pipes[0][1]);
                work(pipes[i][0], pipes[i+1][1], 0, seeds[i]);
                exit(EXIT_SUCCESS);
            case -1:
                perror("Fork:");
                exit(EXIT_FAILURE);
        }
    }
    for (int j = 1; j < TRIANGLE-1; j++) {
            close(pipes[j][0]);
            close(pipes[j][1]);
    }
    close(pipes[0][0]);
    close(pipes[TRIANGLE-1][1]);
    work(pipes[TRIANGLE - 1][0], pipes[0][1], 1, seeds[TRIANGLE - 1]);

    return 0;
}
