#ifndef UTILS_H
#define UTILS_H

#include "../mensagem.h"

int generate_document_id(const char *title, const char *authors, const char* year, const char *path);

Comando comando(const char* arg);

#endif