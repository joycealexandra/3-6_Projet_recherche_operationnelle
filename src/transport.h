#ifndef INC_3_6_PROJET_RECHERCHE_OPERATIONNELLE_TRANSPORT_H
#define INC_3_6_PROJET_RECHERCHE_OPERATIONNELLE_TRANSPORT_H

#include <stddef.h>

#define CASE_VIDE (-2147483647 - 1)

typedef struct {
    int n, m;
    int *cost;   /* taille n * m */
    int *prov;   /* taille n */
    int *cmd;    /* taille m */
} Probleme;

typedef struct {
    int n, m;
    int *flow;   /* taille n * m */
    char *base;  /* taille n * m */
} Proposition;

#define IDX(m, i, j) ((size_t)(i) * (size_t)(m) + (size_t)(j))

extern int VERBOSE;

/* Allocation et liberation */
int allouer_probleme(Probleme *p, int n, int m);
void liberer_probleme(Probleme *p);
int allouer_proposition(Proposition *q, int n, int m);
void init_proposition(Proposition *q, int n, int m);
void liberer_proposition(Proposition *q);

/* Lecture et affichages */
int lire_probleme(const char *fichier, Probleme *p);

void afficher_couts(const Probleme *p);
void afficher_proposition(const Probleme *p, const Proposition *q, const char *titre);
void afficher_potentiels(const Probleme *p, const int *E, const int *F);
void afficher_marginaux(const Probleme *p, const int *E, const int *F);
void print_table(const char *titre, int n, int m, const int *matrice,
                 int pas, const int *droite, const char *titre_droite,
                 const int *bas, const char *titre_bas);

/* Algorithmes */
void nord_ouest(const Probleme *p, Proposition *q);
void balas_hammer(const Probleme *p, Proposition *q);
long long cout_total(const Probleme *p, const Proposition *q);

int detecter_cycle(const Proposition *q, int *cyc);
int composantes(const Proposition *q, int *comp, int *file);
void calculer_potentiels(const Probleme *p, const Proposition *q, int *E, int *F, char *seen, int *file);
long long  marche_pied(const Probleme *p, Proposition *q, int *iters);
long long  resoudre_probleme(const Probleme *p, int algo);

/* Complexite */
void generer_probleme(Probleme *p, int n);
int etude_complexite(int R, const int *tailles, int nb_tailles);

#endif