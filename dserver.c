#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

#define pipe_read "pipes/pipe_entrada"
#define pipe_write "pipes/pipe_saida"

int main (int argc, char** argv){
    int fd_read = open(pipe_read, O_RDONLY);
    int fd_write;
    int read_size;
    char buffer[1024];
    if((read_size = read(fd_read, buffer, 1024)) > 0){
        fd_write = open(pipe_write, O_WRONLY);
        if((write(fd_write, buffer, read_size)) < 0){
            perror("Erro ao escrever");
        }
    }
    else {
        perror("Erro a ler");
    }

    close(fd_read);
    close(fd_write);
    return 1;
}