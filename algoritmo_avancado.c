#define _CRT_SECURE_NO_WARNINGS  // ← Solução rápida para C4996 no MSVC

/* detective_quest.c
   Desafio Detective Quest
   Implementação: árvore de salas (binária), BST de pistas e tabela hash de suspeitos.
   Compilar: gcc -o detective_quest detective_quest.c
   (ou no Visual Studio: crie um projeto C e adicione este arquivo)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* === C4669 - (mantido comentário explicativo) ===
   Este código não usa tipos gerenciados, logo não dispara C4669.
   Mas se estiver usando /clr, pode usar:
   #pragma warning(disable:4669)
*/

/* -------------------------
   Estrutura: Mapa (Árvore Binária)
   ------------------------- */
typedef struct Sala {
    char nome[64];
    struct Sala* esq;
    struct Sala* dir;
} Sala;

/* Funções das salas */
Sala* criarSala(const char* nome) {
    Sala* s = (Sala*)malloc(sizeof(Sala));
    if (!s) { perror("malloc"); exit(EXIT_FAILURE); }
    strncpy(s->nome, nome, sizeof(s->nome) - 1);
    s->nome[sizeof(s->nome) - 1] = '\0';
    s->esq = s->dir = NULL;
    return s;
}

/* -------------------------
   Estrutura: Pistas (BST)
   ------------------------- */
typedef struct Pista {
    char* texto;
    struct Pista* esq;
    struct Pista* dir;
} Pista;

static char* my_strdup(const char* s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char* r = (char*)malloc(n);
    if (!r) { perror("malloc"); exit(EXIT_FAILURE); }
    memcpy(r, s, n);
    return r;
}

Pista* inserirPistaBST(Pista* root, const char* texto) {
    if (!root) {
        Pista* n = (Pista*)malloc(sizeof(Pista));
        if (!n) { perror("malloc"); exit(EXIT_FAILURE); }
        n->texto = my_strdup(texto);
        n->esq = n->dir = NULL;
        return n;
    }
    int cmp = strcmp(texto, root->texto);
    if (cmp < 0) root->esq = inserirPistaBST(root->esq, texto);
    else if (cmp > 0) root->dir = inserirPistaBST(root->dir, texto);
    return root;
}

void listarPistasEmOrdem(Pista* root) {
    if (!root) return;
    listarPistasEmOrdem(root->esq);
    printf(" - %s\n", root->texto);
    listarPistasEmOrdem(root->dir);
}

void liberarPistas(Pista* root) {
    if (!root) return;
    liberarPistas(root->esq);
    liberarPistas(root->dir);
    free(root->texto);
    free(root);
}

/* -------------------------
   Estrutura: Suspeitos + Tabela Hash
   ------------------------- */

#define HASH_SIZE 101

typedef struct PistaNode {
    char* texto;
    struct PistaNode* prox;
} PistaNode;

typedef struct Suspeito {
    char* nome;
    PistaNode* pistas;
    int contador;
    struct Suspeito* prox;
} Suspeito;

Suspeito* tabela[HASH_SIZE] = { NULL };

unsigned int hash_nome(const char* s) {
    unsigned int sum = 0;
    while (*s) { sum = (sum * 31u) + (unsigned char)(*s); s++; }
    return sum % HASH_SIZE;
}

Suspeito* buscarSuspeito(const char* nome) {
    unsigned int h = hash_nome(nome);
    Suspeito* p = tabela[h];
    while (p) {
        if (strcmp(p->nome, nome) == 0) return p;
        p = p->prox;
    }
    return NULL;
}

Suspeito* criarSuspeito(const char* nome) {
    Suspeito* s = (Suspeito*)malloc(sizeof(Suspeito));
    if (!s) { perror("malloc"); exit(EXIT_FAILURE); }
    s->nome = my_strdup(nome);
    s->pistas = NULL;
    s->contador = 0;
    s->prox = NULL;
    return s;
}

void inserirHash(const char* pista_texto, const char* nome_suspeito) {
    unsigned int h = hash_nome(nome_suspeito);
    Suspeito* s = buscarSuspeito(nome_suspeito);
    if (!s) {
        s = criarSuspeito(nome_suspeito);
        s->prox = tabela[h];
        tabela[h] = s;
    }
    PistaNode* q = s->pistas;
    while (q) {
        if (strcmp(q->texto, pista_texto) == 0) return;
        q = q->prox;
    }
    PistaNode* pn = (PistaNode*)malloc(sizeof(PistaNode));
    pn->texto = my_strdup(pista_texto);
    pn->prox = s->pistas;
    s->pistas = pn;
    s->contador++;
}

void listarAssociacoes(void) {
    printf("\n=== Suspeitos e suas pistas ===\n");
    for (int i = 0; i < HASH_SIZE; ++i) {
        Suspeito* s = tabela[i];
        while (s) {
            printf("%s (pistas: %d)\n", s->nome, s->contador);
            PistaNode* p = s->pistas;
            while (p) {
                printf("   - %s\n", p->texto);
                p = p->prox;
            }
            s = s->prox;
        }
    }
}

Suspeito* suspeitoMaisProvavel(void) {
    Suspeito* melhor = NULL;
    for (int i = 0; i < HASH_SIZE; ++i) {
        Suspeito* s = tabela[i];
        while (s) {
            if (!melhor || s->contador > melhor->contador)
                melhor = s;
            s = s->prox;
        }
    }
    return melhor;
}

void liberarHash(void) {
    for (int i = 0; i < HASH_SIZE; ++i) {
        Suspeito* s = tabela[i];
        while (s) {
            Suspeito* next_s = s->prox;
            PistaNode* p = s->pistas;
            while (p) {
                PistaNode* next_p = p->prox;
                free(p->texto);
                free(p);
                p = next_p;
            }
            free(s->nome);
            free(s);
            s = next_s;
        }
        tabela[i] = NULL;
    }
}

/* -------------------------
   Eventos ao entrar nas salas
   ------------------------- */
void acionarEventosAoEntrar(Sala* s, Pista** raizPistas) {
    if (!s) return;

    if (strcmp(s->nome, "Biblioteca") == 0) {
        const char* p = "Folha arrancada com iniciais 'J.F.'";
        printf("[Nova pista encontrada] %s\n", p);
        *raizPistas = inserirPistaBST(*raizPistas, p);
        inserirHash(p, "Joaquina");

    }
    else if (strcmp(s->nome, "Cozinha") == 0) {
        const char* p = "Cheiro de gás e luvas descartáveis";
        printf("[Nova pista encontrada] %s\n", p);
        *raizPistas = inserirPistaBST(*raizPistas, p);
        inserirHash(p, "Marcos");
        inserirHash(p, "Joaquina");

    }
    else if (strcmp(s->nome, "Sotao") == 0 || strcmp(s->nome, "Sótão") == 0) {
        const char* p = "Pegadas de lama subindo para o sótão";
        printf("[Nova pista encontrada] %s\n", p);
        *raizPistas = inserirPistaBST(*raizPistas, p);
        inserirHash(p, "Rafael");

    }
    else if (strcmp(s->nome, "Hall de Entrada") == 0) {
        const char* p = "Bilhete rasgado com a palavra 'vingança'";
        printf("[Nova pista encontrada] %s\n", p);
        *raizPistas = inserirPistaBST(*raizPistas, p);
        inserirHash(p, "Marcos");

    }
    else if (strcmp(s->nome, "Jardim") == 0) {
        const char* p = "Fósforos molhados perto do canteiro";
        printf("[Nova pista encontrada] %s\n", p);
        *raizPistas = inserirPistaBST(*raizPistas, p);
        inserirHash(p, "Rafael");
        inserirHash(p, "Joaquina");
    }
}

/* -------------------------
   Explorar salas
   ------------------------- */
void explorarSalas(Sala* atual, Pista** raizPistas) {
    if (!atual) return;
    Sala* cursor = atual;
    char cmd[8];

    while (1) {
        printf("\nSala atual: %s\n", cursor->nome);
        acionarEventosAoEntrar(cursor, raizPistas);

        printf("Opções: (e) esquerda, (d) direita, (v) ver pistas, (h) ver suspeitos, (s) sair\n");
        printf("Escolha: ");
        if (!fgets(cmd, sizeof(cmd), stdin)) return;

        cmd[strcspn(cmd, "\r\n")] = '\0';

        if (strcmp(cmd, "e") == 0) {
            if (cursor->esq) cursor = cursor->esq;
            else printf("Não há sala à esquerda.\n");

        }
        else if (strcmp(cmd, "d") == 0) {
            if (cursor->dir) cursor = cursor->dir;
            else printf("Não há sala à direita.\n");

        }
        else if (strcmp(cmd, "v") == 0) {
            printf("\n--- Pistas coletadas ---\n");
            listarPistasEmOrdem(*raizPistas);

        }
        else if (strcmp(cmd, "h") == 0) {
            listarAssociacoes();
            Suspeito* m = suspeitoMaisProvavel();
            if (m) printf("\nSuspeito mais provável: %s\n", m->nome);
            else printf("\nNenhum suspeito ainda.\n");

        }
        else if (strcmp(cmd, "s") == 0) {
            printf("Saindo...\n");
            break;

        }
        else {
            printf("Comando inválido.\n");
        }
    }
}

/* -------------------------
   Construção do mapa
   ------------------------- */
Sala* construirMapaExemplo(void) {
    Sala* hall = criarSala("Hall de Entrada");
    Sala* bib = criarSala("Biblioteca");
    Sala* coz = criarSala("Cozinha");
    Sala* sot = criarSala("Sótão");
    Sala* jard = criarSala("Jardim");
    Sala* ofic = criarSala("Oficina");

    hall->esq = bib;
    hall->dir = coz;
    bib->esq = jard;
    bib->dir = sot;
    coz->dir = ofic;

    return hall;
}

void liberarMapa(Sala* root) {
    if (!root) return;
    liberarMapa(root->esq);
    liberarMapa(root->dir);
    free(root);
}

/* -------------------------
   MAIN
   ------------------------- */
int main(void) {
    Sala* mapa = construirMapaExemplo();
    Pista* raizPistas = NULL;

    printf("=== Detective Quest ===\n");

    explorarSalas(mapa, &raizPistas);

    printf("\nPistas finais:\n");
    listarPistasEmOrdem(raizPistas);

    listarAssociacoes();

    Suspeito* m = suspeitoMaisProvavel();
    if (m) printf("\nSuspeito mais provável: %s\n", m->nome);

    liberarPistas(raizPistas);
    liberarHash();
    liberarMapa(mapa);

    return 0;
}
