#include "../src/transport.h"
#include <stdio.h>

/* Lecture au format de l'enonce (page 3) : n m, puis une ligne
   par fournisseur (m couts suivis de sa provision), puis les commandes.
   Retourne 1 si la lecture reussit, 0 sinon. */
int lire_probleme(const char *fichier, Probleme *p)
{
    if (p == NULL || fichier == NULL)
        return 0;

    p->n = 0;
    p->m = 0;
    FILE *f = fopen(fichier, "r");
    if (f == NULL) {
        fprintf(stderr, "Impossible d'ouvrir %s\n", fichier);
        return 0;
    }

    if (fscanf(f, "%d%d", &p->n, &p->m) != 2 ||
        p->n <= 0 || p->n > MAX || p->m <= 0 || p->m > MAX)
        goto erreur;

    long long total_prov = 0, total_cmd = 0;

    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            if (fscanf(f, "%d", &p->cost[i][j]) != 1)
                goto erreur;
        }
        /* La provision est le dernier nombre de la ligne. */
        if (fscanf(f, "%d", &p->prov[i]) != 1 || p->prov[i] < 0)
            goto erreur;
        total_prov += p->prov[i];
    }

    for (int j = 0; j < p->m; j++) {
        if (fscanf(f, "%d", &p->cmd[j]) != 1 || p->cmd[j] < 0)
            goto erreur;
        total_cmd += p->cmd[j];
    }

    /* Le sujet ne traite que les problemes equilibres. */
    if (total_prov != total_cmd) {
        fprintf(stderr, "Probleme non equilibre : %s\n", fichier);
        fclose(f);
        p->n = p->m = 0;
        return 0;
    }

    /* Refuser les donnees supplementaires inattendues. */
    char extra;
    if (fscanf(f, " %c", &extra) == 1 || ferror(f))
        goto erreur;

    fclose(f);
    return 1;

erreur:
    fprintf(stderr, "Format de probleme invalide : %s\n", fichier);
    fclose(f);
    p->n = 0;
    p->m = 0;
    return 0;
}

/* Fonction commune aux affichages, privee a ce fichier.
   q != NULL : flux ; E et F != NULL : potentiels ou couts marginaux.
   Sinon : couts de transport. */
static void afficher_table_interne(const Probleme *p, const Proposition *q,
                        const int *E, const int *F, int marginal)
{
    int avec_quantites = (E == NULL || F == NULL);

    printf("%12s", "");
    for (int j = 0; j < p->m; j++) {
        char nom[16];
        snprintf(nom, sizeof nom, "C%d", j + 1);
        printf("%12s", nom);
    }
    if (avec_quantites)
        printf("%12s", "Provision");
    printf("\n");

    for (int i = 0; i < p->n; i++) {
        char nom[16];
        snprintf(nom, sizeof nom, "P%d", i + 1);
        printf("%12s", nom);
        for (int j = 0; j < p->m; j++) {
            if (q != NULL) {
                /* '-' : hors base ; 0 : arete de base de flux nul. */
                if (q->base[i][j])
                    printf("%12d", q->flow[i][j]);
                else
                    printf("%12s", "-");
            } else if (E != NULL && F != NULL) {
                long long potentiel = (long long)E[i] - F[j];
                if (marginal)
                    printf("%12lld", (long long)p->cost[i][j] - potentiel);
                else
                    printf("%12lld", potentiel);
            } else {
                printf("%12d", p->cost[i][j]);
            }
        }
        if (avec_quantites)
            printf("%12d", p->prov[i]);
        printf("\n");
    }

    if (avec_quantites) {
        printf("%12s", "Commande");
        for (int j = 0; j < p->m; j++)
            printf("%12d", p->cmd[j]);
        printf("\n");
    }
}

void afficher_couts(const Probleme *p)
{
    printf("\nMatrice des couts de transport :\n");
    afficher_table_interne(p, NULL, NULL, NULL, 0);
}

void afficher_proposition(const Probleme *p, const Proposition *q,
                          const char *titre)
{
    printf("\n%s\n", titre);
    afficher_table_interne(p, q, NULL, NULL, 0);
    printf("- : hors base ; 0 : arete de base de flux nul.\n");
}

void afficher_potentiels(const Probleme *p, const int *E, const int *F)
{
    printf("\nTable des couts potentiels E(Pi) - E(Cj) :\n");
    afficher_table_interne(p, NULL, E, F, 0);
}

void afficher_marginaux(const Probleme *p, const int *E, const int *F)
{
    printf("\nTable des couts marginaux :\n");
    afficher_table_interne(p, NULL, E, F, 1);
}

/* Affichage generique partage avec Balas-Hammer.
   pas : nombre de colonnes reservees par ligne dans la matrice. */
static void afficher_entete(const char *texte)
{
    int octets_supp = 0;
    for (const unsigned char *c = (const unsigned char *)texte; *c; c++)
        if ((*c & 0xC0) == 0x80) octets_supp++;
    printf("%*s", 12 + octets_supp, texte);
}

static void afficher_case(int valeur)
{
    if (valeur == CASE_VIDE) printf("%12s", "-");
    else printf("%12d", valeur);
}

void print_table(const char *titre, int n, int m, const int *matrice,
                 int pas, const int *droite, const char *titre_droite,
                 const int *bas, const char *titre_bas)
{
    char nom[16];
    if (titre) printf("\n%s\n", titre);
    printf("%12s", "");
    for (int j = 0; j < m; j++) {
        snprintf(nom, sizeof nom, "C%d", j + 1);
        printf("%12s", nom);
    }
    if (droite) afficher_entete(titre_droite ? titre_droite : "");
    printf("\n");
    for (int i = 0; i < n; i++) {
        snprintf(nom, sizeof nom, "P%d", i + 1);
        printf("%12s", nom);
        for (int j = 0; j < m; j++) afficher_case(matrice[(size_t)i * pas + j]);
        if (droite) afficher_case(droite[i]);
        printf("\n");
    }
    if (bas) {
        afficher_entete(titre_bas ? titre_bas : "");
        for (int j = 0; j < m; j++) afficher_case(bas[j]);
        printf("\n");
    }
}
