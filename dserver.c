#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "documento.h"
#include "mensagem.h"



int main (int argc, char** argv){
    int fd_read = open("pipes/pipe", O_RDONLY);
    if (fd_read == -1) {
        perror("Erro ao abrir o FIFO para leitura");
        _exit(0);
    }

    HEADER h;
    read(fd_read, &h, sizeof(HEADER));
    
    char* buffer = malloc(h.data_size);
    int read_size = read(fd_read, buffer, h.data_size);
   
    close (fd_read);
    
    buffer[read_size] = '\0';

    printf("%s\n", buffer);

    fflush(stdout);

    switch (h.tipo)
    {
    case CMD_A:{
        char* fields[4];
        int i = 0;
        char* token = strtok(buffer, "|");

        while (token && i < 4) {
            fields[i++] = strdup(token);
            token = strtok(NULL, "|");
        }

        DOC doc = construir_doc(fields);

        int fd_write = open("pipes/pipe", O_WRONLY);
        if(write(fd_write, doc, size()) < 0){
            perror("Erro ao escrever");
            _exit(0);
        }

        close(fd_write);

        for (int j = 0; j < i; j++) free(fields[j]);
        break;
    }
    default:
        break;
    }
    

    return 1;
}