#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "documento.h"
#include "mensagem.h"
#include "tabela.h"


int main (int argc, char** argv){
    int running = 1;

    tabela_init();

    while (running) {
        int fd_read = open("pipes/pipe", O_RDONLY);
        if (fd_read == -1) {
            perror("Erro ao abrir o FIFO para leitura");
            _exit(1);
        }

        HEADER h;
        if (read(fd_read, &h, sizeof(HEADER)) <= 0) {
            close(fd_read);
            continue;
        }

        char* buffer = malloc(h.data_size);
        int read_size = read(fd_read, buffer, h.data_size);
        buffer[read_size] = '\0';
        close(fd_read);

        switch (h.tipo) {
            case CMD_A: {
                char* fields[4];
                int i = 0;
                char* token = strtok(buffer, "|");

                while (token && i < 4)
                    fields[i++] = strdup(token), token = strtok(NULL, "|");

                DOC doc = construir_doc(fields);
                int id = tabela_add(doc);

                int fd_write = open("pipes/pipe", O_WRONLY);
                write(fd_write, doc, size());
                close(fd_write);

                for (int j = 0; j < i; j++) free(fields[j]);
                break;
            }

            case CMD_C: {
                int id = atoi(buffer);

                printf("%d\n", id);

                DOC doc = tabela_get(id);

                int fd_write = open("pipes/pipe", O_WRONLY); 

                if (doc == NULL){
                    DOC vazio = create_doc();
                    set_titulo(vazio, "<nao encontrado>");
                    set_autores(vazio, "-");
                    set_ano(vazio, "-");
                    set_path(vazio, "-");
                    set_id(vazio, -1);

                    write(fd_write, vazio, size());
                    free_doc(vazio);
                    
                }
                else{
                    write(fd_write, doc, size());
                }

                close(fd_write);
                break;
            }

            case CMD_D:{
                int id = atoi(buffer);
                int i = tabela_remove(id);
                if (i == 1){
                    printf ("REMOVEU\n");
                    fflush(stdout);
                }
                break;
            }
            case CMD_F: {
                running = 0;
                break;
            }

            default:
                break;
        }

        free(buffer);
    }

    tabela_destroy();
    return 0;
}
