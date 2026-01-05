#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    printf("Client application started.\n");
    // Client implementation goes here
    pid_t pid;
    for (int i = 0; i < 20; i++) {
        pid = fork();
        if (pid < 0) {
            perror("Fork");
            return 1;
        } else if (pid == 0) {
            // printf("Hello from child! PID = %d\n", getpid());
            execlp("curl", "curl", "127.0.0.1:8080", NULL);
            exit(0);
        }
    }
    for (int i = 0; i < 10; i++) {
        wait(NULL);
    }
    return 0;
}