#include <stdio.h>
#include <string.h>
#include "utils.h"


unsigned int hash(const char *str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;  
    }
    return hash;
}

int generate_document_id(const char *title, const char *authors, const char* year, const char *path) {
    char combined_string[512];
    snprintf(combined_string, sizeof(combined_string), "%s|%s|%s|%s", title, authors, year, path);
    
    return hash(combined_string) % 1000000;  
}

Comando comando(const char* arg) {
    if (strcmp(arg, "-a") == 0) return CMD_A;
    if (strcmp(arg, "-c") == 0) return CMD_C;
    if (strcmp(arg, "-d") == 0) return CMD_D;
    if (strcmp(arg, "-l") == 0) return CMD_L;
    if (strcmp(arg, "-s") == 0) return CMD_S;
    if (strcmp(arg, "-f") == 0) return CMD_F;
    return CMD_INVALID;
}