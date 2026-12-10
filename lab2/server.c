#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8087

static volatile sig_atomic_t was_sighup = 0;

void sighup_handler(int sig) {
    (void)sig;
    was_sighup = 1;
}

int main(void) {
    int server_fd, client_fd = -1;
    struct sockaddr_in address;
    sigset_t mask, orig_mask;
    struct sigaction sa;

    sigemptyset(&mask);
    sigaddset(&mask, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &mask, &orig_mask) == -1) {
        perror("sigprocmask");
        return EXIT_FAILURE;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sighup_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGHUP, &sa, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 16) == -1) {
        perror("listen");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Сервер запущен на порту %d PID: %d\n", PORT, getpid());
    
    while (1) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        int max_fd = server_fd;
        if (client_fd != -1) {
            FD_SET(client_fd, &readfds);
            if (client_fd > max_fd) max_fd = client_fd;
        }
        int activity = pselect(max_fd + 1, &readfds, NULL, NULL, NULL, &orig_mask);

        if (activity == -1) {
            if (errno != EINTR) {
                perror("pselect");
                break;
            }
        }

        if (was_sighup) {
            printf("[СИГНАЛ] Получен SIGHUP\n");
            was_sighup = 0;
        }

        if (activity > 0) {
            if (FD_ISSET(server_fd, &readfds)) {
                struct sockaddr_in client_addr;
                socklen_t addrlen = sizeof(client_addr);
                int new_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addrlen);
                
                if (new_fd >= 0) {
                    printf("[СЕТЬ] Новое подключение от %s:%d (fd=%d)\n",
                           inet_ntoa(client_addr.sin_addr),
                           ntohs(client_addr.sin_port), new_fd);

                    if (client_fd == -1) {
                        client_fd = new_fd;
                        printf("[СЕТЬ] Соединение принято\n");
                    } else {
                        printf("[СЕТЬ] Новое подключение от %s:%d (fd=%d). Сразу закрываем, т.к. уже есть обрабатываемое подключение\n",
                            inet_ntoa(client_addr.sin_addr),
                           ntohs(client_addr.sin_port), new_fd);
                        close(new_fd);
                    }
                }
            }

            if (client_fd != -1 && FD_ISSET(client_fd, &readfds)) {
                char buf[1024];
                ssize_t n = read(client_fd, buf, sizeof(buf));
                
                if (n > 0) {
                    printf("[СЕТЬ] Получено %zd байт данных.\n", n);
                } else if (n == 0) {
                    printf("[СЕТЬ] Клиент закрыл соединение (fd=%d).\n", client_fd);
                    close(client_fd);
                    client_fd = -1;
                } else {
                    if (errno != EINTR && errno != EAGAIN) {
                        perror("read");
                        close(client_fd);
                        client_fd = -1;
                    }
                }
            }
        }
    }

    if (client_fd != -1) close(client_fd);
    close(server_fd);
    return 0;
}