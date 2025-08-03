#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>
#include <linux/input.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#define KEYBOARD_EVENT "/dev/input/event4"
#define TABLE_COUNT 13

char *table[] = {
    "∀",
    "∃",
    "∈",
    "⊆",
    "⊊",
    "∪",
    "∩",
    "⇒",
    "ℝ",
    "≥",
    "¬",
    "∂",
    "∫"
};
int fd;
Display *dpy;
void close_fd(){
    printf("\n\nFechando fd\n\n");
    close(fd);
    XCloseDisplay(dpy);
    printf("\n\nFd fechado\n\n");

}
void handle_sigint(int sig) {
    printf("\n[!] Ctrl+C detectado (SIGINT), encerrando...\n");
    close_fd();
    XCloseDisplay(dpy);
    exit(0);
}
void simulate_ctrl_v_xtest(Display *dpy){
    XTestFakeKeyEvent(dpy, XKeysymToKeycode(dpy, XK_Control_L), True, 0);
    XTestFakeKeyEvent(dpy, XKeysymToKeycode(dpy, XK_V), True,0);
    XTestFakeKeyEvent(dpy, XKeysymToKeycode(dpy, XK_V), False,0);
    XTestFakeKeyEvent(dpy, XKeysymToKeycode(dpy, XK_Control_L), False, 0);
    XFlush(dpy);
}
double time_diff_ms(struct timeval *start, struct timeval *end) {
    return (end->tv_sec - start->tv_sec) * 1000.0 +
    (end->tv_usec - start->tv_usec) / 1000.0;
}
int main(){
    dpy = XOpenDisplay(NULL);
    struct input_event ie;
    fd = open(KEYBOARD_EVENT, O_RDONLY);
    if(fd < 0){
        printf("Não foi possível abrir o event do keyboard");
        exit(1);
    }
    pid_t p;
    p = fork();
    if(p < 0){
        exit(1);
    }
    if(p > 0){
        exit(0);
    }
    atexit(close_fd);
    signal(SIGINT, handle_sigint);
    int times = 0;
    struct timeval sTimeStart;
    struct timeval sTimeEnd;
    struct timeval sTimeS;
    gettimeofday(&sTimeStart, NULL);
    while(1){
        fd_set readers;
        FD_ZERO(&readers);
        FD_SET(fd, &readers);
        gettimeofday(&sTimeEnd, NULL);
        if(time_diff_ms(&sTimeStart, &sTimeEnd)> 500 && times){
            if (times > 0) {
                int idx = (times <= TABLE_COUNT) ? times - 1 : TABLE_COUNT - 1;
                FILE* fdx = popen("xclip -selection clipboard","w");
                if(fdx){
                    fputs(table[idx], fdx);
                    pclose(fdx);
                    simulate_ctrl_v_xtest(dpy);
                }
                else exit(1);
            }
            times = 0;
        }

        sTimeS.tv_sec = 0;
        sTimeS.tv_usec = 100000;  // 100 ms, por exemplo, timeout para não travar o loop
        ssize_t selectResponse = select(fd + 1, &readers, NULL, NULL, &sTimeS);
        if(selectResponse < 0){
            exit(1);
        }
        else if(selectResponse == 1){
            ssize_t size = read(fd, &ie, sizeof(struct input_event));
            if(size == -1){
                exit(1);
            }
            if(size== sizeof(struct input_event)) {
                if(ie.type == EV_KEY && ie.value == 0 && ie.code == KEY_CALC) {
                    gettimeofday(&sTimeStart, NULL);
                    times++;
                };
                fflush(stdout);
            }
        }

    }

    printf("size: %ld", sizeof(ie));
    return 0;
}
