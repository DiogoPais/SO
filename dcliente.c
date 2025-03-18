#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

#define pipe_write "pipes/pipe_entrada"
#define pipe_read "pipes/pipe_saida"

int main (int argc, char** argv){
    char buffer[] = "Olá mundo!";
    printf("A iniciar servidor ...\n");
    fflush(stdout);
    
    int fd_write = open(pipe_write, O_WRONLY);
    if(fd_write < 0){
        perror("Erro a abrir pipe escrita");
        return 1;
    }
    
    printf("Servidor aberto!\n");
    fflush(stdout);

    if((write(fd_write, buffer, sizeof(buffer))) < 0){
        perror("Erro ao escrever");
    }

    printf("Mensagem enviada\n");
    fflush(stdout);

    int fd_read = open(pipe_read, O_RDONLY);
    if(fd_read < 0){
        perror("Erro a abrir pipe leitura");
        return 1;
    }

    char buffer2[1024];

    int read_size;

    if((read_size = read(fd_read, buffer2, 1024)) > 0){
        char b[2024] = "Mensagem recebida: ";
        strcat(b, buffer2);
        write(1, b, sizeof(b));
        close (fd_read);
        close (fd_write);
        return 0;
    }

    close (fd_read);
    close (fd_write);
    return 1;
}