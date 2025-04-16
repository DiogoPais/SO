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
                char fifoname[100];
                snprintf(fifoname, sizeof(fifoname), "pipes/%s",h.pid);
                
                while (token && i < 4)
                    fields[i++] = strdup(token), token = strtok(NULL, "|");

                DOC doc = construir_doc(fields);
                int id = tabela_add(doc);

                int fd_write = open(fifoname, O_WRONLY);
                write(fd_write, doc, size());
                close(fd_write);

                for (int j = 0; j < i; j++) free(fields[j]);
                break;
            }

            case CMD_C: {
                int id = atoi(buffer);

                DOC doc = tabela_get(id);

                char fifoname[100];
                snprintf(fifoname, sizeof(fifoname), "pipes/%s",h.pid);
                
                int fd_write = open(fifoname, O_WRONLY); 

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

            case CMD_L:{
                char *fields[2];
                int i = 0;
                char* token = strtok(buffer, "|");
                char fifoname[100];
                snprintf(fifoname, sizeof(fifoname), "pipes/%s",h.pid);

                while (token && i < 2)
                    fields[i++] = strdup(token), token = strtok(NULL, "|");
                
                DOC doc = tabela_get(atoi(fields[0]));

                char* buffer2[] = {"grep", "-i", "-c", fields[1], get_path(doc), NULL};

                pid_t pid;

                int pipefd[2];
                pipe(pipefd);

                if ((pid = fork()) == 0){
                    close(pipefd[0]);
                    dup2(pipefd[1], STDOUT_FILENO);
                    close(pipefd[1]);

                    execvp(buffer2[0], buffer2);
                } 

                else{
                    close(pipefd[1]);
                    int status;

                    waitpid(pid,&status,0);
                    int fd_write = open (fifoname, O_WRONLY);
                    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
                        char buf[2] = {'0', '\0'};
                        write(fd_write, buf, 2);
                        close(fd_write);
                        close(pipefd[0]);
                        break;
                    }

                    char buffer3[32];

                    int lidos = read(pipefd[0], buffer3, sizeof(buffer3) - 1);

                    buffer3[lidos] = '\0';
                    
                    close(pipefd[0]);

                    write(fd_write, buffer3, lidos+1);

                    close(fd_write);
                }
                
                break;
            }
            case CMD_S: {
                char keyword[100];
                strcpy(keyword, buffer);

                DIR *dir;
                struct dirent *entry;
                char ids[1024] = {0};

                dir = opendir(".");
                if (dir == NULL) {
                    perror("Erro ao abrir diretório");
                    break;
                }

                while ((entry = readdir(dir)) != NULL) {
                    // Só ficheiros normais com .txt
                    if (entry->d_type != DT_REG) continue;
                    if (strlen(entry->d_name) < 5) continue;

                    const char *suffix = entry->d_name + strlen(entry->d_name) - 4;
                    if (strcmp(suffix, ".txt") != 0) continue;

                    printf("[DEBUG] A verificar ficheiro: %s\n", entry->d_name);
                    fflush(stdout);

                    int pipefd[2];
                    if (pipe(pipefd) == -1) {
                        perror("pipe");
                        continue;
                    }

                    pid_t pid = fork();
                    if (pid == -1) {
                        perror("fork");
                        close(pipefd[0]); close(pipefd[1]);
                        continue;
                    }

                    if (pid == 0) { // Filho
                        close(pipefd[0]);
                        dup2(pipefd[1], STDOUT_FILENO);
                        close(pipefd[1]);

                        execlp("grep", "grep", "-l", keyword, entry->d_name, NULL);
                        perror("execlp grep");
                        _exit(1);
                    } else { // Pai
                        close(pipefd[1]);

                        char output[256] = {0};
                        ssize_t n = read(pipefd[0], output, sizeof(output) - 1);
                        close(pipefd[0]);

                        int status;
                        waitpid(pid, &status, 0);

                        if (n > 0) {
                            printf("[DEBUG] Palavra encontrada no ficheiro: %s\n", entry->d_name);
                            fflush(stdout);

                            char nome_base[256];
                            strncpy(nome_base, entry->d_name, sizeof(nome_base));
                            nome_base[sizeof(nome_base) - 1] = '\0';
                            char *dot = strrchr(nome_base, '.');
                            if (dot) *dot = '\0';

                            DOC doc = tabela_get_by_filename(nome_base);
                            if (doc != NULL) {
                                char id_str[20];
                                snprintf(id_str, sizeof(id_str), "%d", get_id(doc));
                                if (ids[0] != '\0') strcat(ids, " ");
                                strcat(ids, id_str);
                            }
                        } else {
                            printf("[DEBUG] Palavra **não** encontrada no ficheiro: %s\n", entry->d_name);
                            fflush(stdout);
                        }
                    }
                }

                closedir(dir);

                // Enviar resposta ao cliente
                char fifoname[100];
                snprintf(fifoname, sizeof(fifoname), "pipes/%s", h.pid);
                printf("[DEBUG] FIFO para resposta: %s\n", fifoname);

                int fd_write = open(fifoname, O_WRONLY);
                if (fd_write != -1) {
                    printf("[DEBUG] A enviar resposta: %s\n", ids);
                    write(fd_write, ids, strlen(ids) + 1);
                    close(fd_write);
                } else {
                    perror("Erro ao abrir FIFO do cliente");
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
    unlink("pipes/pipe");
    tabela_destroy();
    return 0;
}

