#include "tabela.h"
#include "documento.h"
#include <stdlib.h>
#include <stdio.h>

static GHashTable* bd = NULL;

static void free_doc_tab (gpointer data){
    DOC doc = (DOC) data;
    free_doc(doc);
}

void tabela_init() {
    if (!bd) {
        bd = g_hash_table_new_full(
            g_int_hash,
            g_int_equal,
            free,     
            free_doc_tab    
        );
    }
}

void tabela_destroy() {
    if (bd) {
        g_hash_table_destroy(bd);
        bd = NULL;
    }
}

int tabela_add(DOC doc) {
    int id = get_id(doc);
    int* key = malloc(sizeof(int));
    *key = id;
    g_hash_table_insert(bd, key, doc);
    return id;
}

DOC tabela_get(int id) {
    DOC original = (DOC)g_hash_table_lookup(bd, &id);
    if (!original) return NULL;
    return clone(original);
}

int tabela_remove(int id) {
    return g_hash_table_remove(bd, &id); // retorna TRUE (1) se removeu
}

DOC tabela_get_by_filename(const char* filename) {
    GList* values = g_hash_table_get_values(bd);
    for (GList* l = values; l != NULL; l = l->next) {
        DOC doc = (DOC) l->data;
        const char* path = get_path(doc);

        if (path != NULL) {
            const char* file = strrchr(path, '/');
            file = file ? file + 1 : path;

            char* dot = strchr(file, '.');
            if (dot) {
                size_t len = dot - file;
                if (strncmp(file, filename, len) == 0 && filename[len] == '\0') {
                    g_list_free(values);
                    return clone(doc);
                }
            }
        }
    }
    g_list_free(values);
    return NULL;
}