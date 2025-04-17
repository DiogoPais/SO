#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include "documento.h"
#include "mensagem.h"
#include "utils/utils.h"


int main (int argc, char* argv[]){
    
    int fd_write;
    pid_t pid = getpid();
    char pid_str[20];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);

    if (mkfifo("pipes/pipe", 0666) == -1 && errno != EEXIST) {
        perror("Erro ao criar FIFO");
        return 1;
    }

    char fifoname[100];
    snprintf(fifoname, sizeof(fifoname), "pipes/%s",pid_str);
    if (mkfifo(fifoname, 0666) == -1 && errno != EEXIST) {
        perror("Erro ao criar FIFO");
        return 1;
    }

    fd_write = open("pipes/pipe", O_WRONLY);
    if (fd_write < 0) {
        perror("Erro a abrir pipe para escrita");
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
        snprintf(h.pid, sizeof(h.pid), "%s", pid_str);
        write(fd_write, &h, sizeof(HEADER));
        write(fd_write, buffer, h.data_size);

        close(fd_write);

        DOC doc = create_doc();
        int fd_read = open(fifoname, O_RDONLY);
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

    case CMD_C: {
            if (argc < 3) {
                fprintf(stderr, "Uso: %s -c <id>\n", argv[0]);
                return 1;
            }

            HEADER h;

            h.tipo = CMD_C;
            h.data_size = strlen(argv[2]) + 1;
            snprintf(h.pid, sizeof(h.pid), "%s", pid_str);
            write(fd_write, &h, sizeof(HEADER));
            write(fd_write, argv[2], h.data_size);

            close(fd_write);

            int fd_read = open(fifoname, O_RDONLY);
            if (fd_read < 0) {
                perror("Erro ao abrir pipe para leitura");
                return 1;
            }

            DOC doc = create_doc();
            if (read(fd_read, doc, size()) < 0) {
                perror("Erro ao ler resposta do servidor");
            }

            if (get_id(doc) == -1){
                printf ("Documento nao existe\n");
            }
            else {
            printf("Titulo: %s\n", get_titulo(doc));
            printf("Autor: %s\n", get_autores(doc));
            printf("Ano: %s\n", get_ano(doc));
            printf("Path: %s\n", get_path(doc));
            printf("Id: %d\n", get_id(doc));
            }
            
            close(fd_read);
            free_doc(doc);
            break;
        }
    
    case CMD_D: {
            if (argc < 3) {
                fprintf(stderr, "Uso: %s -d <id>\n", argv[0]);
                return 1;
            }
            HEADER h;

            h.tipo = CMD_D;
            h.data_size = strlen(argv[2]) + 1;
            snprintf(h.pid, sizeof(h.pid), "%s", pid_str);
            write(fd_write, &h, sizeof(HEADER));
            write(fd_write, argv[2], h.data_size);

            close(fd_write);
            break;
        }

    case CMD_L:{
        HEADER h;
        char buffer[512];
        snprintf(buffer, sizeof(buffer), "%s|%s", argv[2], argv[3]);
        h.tipo = CMD_L;
        h.data_size = strlen(buffer) + 1;
        snprintf(h.pid, sizeof(h.pid), "%s", pid_str);
        write(fd_write, &h, sizeof(HEADER));
        write(fd_write, buffer, h.data_size);

        close (fd_write);

        int fd_read = open (fifoname, O_RDONLY);

        char buffer2[32];
        read(fd_read,buffer2, sizeof(buffer2));

        printf ("Número de linhas com a palavra %s: %s\n", argv[3], buffer2);

        close (fd_read);

        break;
    }
    case CMD_S: {
        if (argc < 3) {
            fprintf(stderr, "Uso: %s -s <keyword>\n", argv[0]);
            return 1;
        }

        char fifo_cliente[100];
        snprintf(fifo_cliente, sizeof(fifo_cliente), "pipes/%s", pid_str);
        mkfifo(fifo_cliente, 0666);

        // Construir o HEADER corretamente
        HEADER h;
        h.tipo = CMD_S;
        snprintf(h.pid, sizeof(h.pid), "%s", pid_str);
        
        char dados[128];
        if (argc == 4)
            snprintf(dados, sizeof(dados), "%s|%s", argv[2], argv[3]);
        else
            snprintf(dados, sizeof(dados), "%s", argv[2]);

        h.data_size = strlen(dados) + 1;

        write(fd_write, &h, sizeof(HEADER));
        write(fd_write, dados, h.data_size); // Envia os dados corretamente
        close(fd_write);

        // Abrir FIFO do cliente para receber resposta
        int fd_read = open(fifo_cliente, O_RDONLY);
        if (fd_read < 0) {
            perror("Erro ao abrir FIFO do cliente para leitura");
            unlink(fifo_cliente);
            return 1;
        }

        char buffer[512];
        int n = read(fd_read, buffer, sizeof(buffer) - 1);
        if (n >= 0) {
            buffer[n] = '\0';

            char output[1024];
            int len = 0;

            len += snprintf(output + len, sizeof(output) - len, "[");

            // Considerar como separadores espaço, quebra de linha ou tabulação
            char *token = strtok(buffer, " \n\t");
            int first = 1;

            while (token) {
                if (!first) {
                    len += snprintf(output + len, sizeof(output) - len, ", ");
                }
                len += snprintf(output + len, sizeof(output) - len, "%s", token);
                first = 0;
                token = strtok(NULL, " \n\t");
            }

            len += snprintf(output + len, sizeof(output) - len, "]\n");

            write(1, output, len);
        }


        close(fd_read);
        unlink(fifo_cliente);
        break;
    }


    case CMD_F:{
        HEADER h;

        h.tipo = CMD_F;
        h.data_size = 0;
        snprintf(h.pid, sizeof(h.pid), "%s", pid_str);
        write(fd_write, &h, sizeof(HEADER));
        break;
    }
    
    default:
        break;
    }

    unlink(fifoname);
    
    
    return 1;
}