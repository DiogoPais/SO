#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "documento.h"
#include "mensagem.h"
#include "utils/utils.h"


int main (int argc, char* argv[]){
    
    mkfifo("pipes/pipe", 0666);
    int fd_write = open("pipes/pipe", O_WRONLY);
    if(fd_write < 0){
        perror("Erro a abrir pipe escrita");
        return 1;
    }

    Comando cmd = comando(argv[1]);

    switch (cmd)
    {
    case CMD_A:{
        char buffer[512];
        snprintf(buffer, sizeof(buffer), "%s|%s|%s|%s",
                 argv[2], argv[3], argv[4], argv[5]);

        HEADER h;

        h.tipo = CMD_A;
        h.data_size = strlen(buffer) + 1;

        write(fd_write, &h, sizeof(HEADER));
        write(fd_write, buffer, h.data_size);

        close(fd_write);

        DOC doc = create_doc();
        int fd_read = open("pipes/pipe", O_RDONLY);
        if(fd_read < 0){
            perror("Erro a abrir pipe leitura");
            return 1;
        }
        if(read(fd_read, doc, size()) < 0){
            perror("Exato");
        }

        printf("Titulo: %s\n", get_titulo(doc));
        printf("Autor: %s\n", get_autores(doc));
        printf("Ano: %s\n", get_ano(doc));
        printf("Path: %s\n", get_path(doc));
        printf("Id: %d\n", get_id(doc));

        close(fd_read);
        break;
    }
    
    default:
        break;
    }
    
    
    unlink("pipes/pipe");
    return 1;
}