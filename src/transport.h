//
// Created by HP on 08/12/2026.
//

#ifndef INC_3_6_PROJET_RECHERCHE_OPERATIONNELLE_TRANSPORT_H
#define INC_3_6_PROJET_RECHERCHE_OPERATIONNELLE_TRANSPORT_H
#define MAX 400

typedef struct
{
    int n,m;
    int cost[MAX][MAX];
    int prov[MAX];
    int cmd[MAX];
}Probleme;

typedef struct
{
    int n,m;
    int flow[MAX][MAX];
    char base[MAX][MAX];
}Proposition;

extern int VERBOSE;
void init_proposition(Proposition *q,int n,int m);
int lire_probleme(const char *fichier, Probleme *p);
void afficher_couts(const Probleme *p);
void afficher_proposition(const Probleme *p, const Proposition *q, const char *titre);
void afficher_potentiels(const Probleme *p, const int *E, const int *F);
void afficher_marginaux(const Probleme *p, const int *E, const int *F);
void nord_ouest(const Probleme *p, Proposition *q);
void balas_hammer(const Probleme *p, Proposition *q);
long long cout_total(const Probleme *p, const Proposition *q);


    int detecter_cycle(const Proposition *q, int *cyc);
int composantes(const Proposition *q, int *comp, int *file);
void calculer_potentiels(const Probleme *p, const Proposition *q, int *E, int *F,char *seen, int *file);
int marche_pied(const Probleme *p, Proposition *q, int *iters);
int resoudre_probleme(const Probleme *p, int algo);
void generer_probleme(Probleme *p, int n);
int etude_complexite(int R, const int *tailles, int nb_tailles);
#endif //INC_3_6_PROJET_RECHERCHE_OPERATIONNELLE_TRANSPORT_H
