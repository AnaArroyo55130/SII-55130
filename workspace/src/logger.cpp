#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <math.h>

int main(int argc, char **argv) {
    int fd;
    char buffer[1024];

    // borrar FIFO por si existiera previamente
    unlink("/tmp/fifo_logger");

    if (mkfifo("/tmp/fifo_logger", 0666) < 0) {
        perror("No puede crearse el FIFO del logger");
        return 1;
    }

    if ((fd = open("/tmp/fifo_logger", O_RDONLY)) < 0) {
        perror("No puede abrirse el FIFO del logger");
        return 1;
    }

    ssize_t n;
    while ((n = read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[n] = '\0';
        printf("%s\n", buffer);
        fflush(stdout);
    }

    close(fd);
    unlink("/tmp/fifo_logger");
    return 0;
}
