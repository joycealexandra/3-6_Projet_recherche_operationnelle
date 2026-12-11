#include "transport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXIT 50000

int VERBOSE = 1;


int allouer_probleme(Probleme *p, int n, int m)
{
    if (!p || n <= 0 || m <= 0) return 0;
    p->n = n;
    p->m = m;
    p->cost = malloc((size_t)n * (size_t)m * sizeof(int));
    p->prov = malloc((size_t)n * sizeof(int));
    p->cmd  = malloc((size_t)m * sizeof(int));

    if (!p->cost || !p->prov || !p->cmd) {
        liberer_probleme(p);
        return 0;
    }
    return 1;
}

void liberer_probleme(Probleme *p)
{
    if (!p) return;
    free(p->cost);
    free(p->prov);
    free(p->cmd);
    p->cost = NULL;
    p->prov = NULL;
    p->cmd  = NULL;
    p->n = 0;
    p->m = 0;
}

int allouer_proposition(Proposition *q, int n, int m)
{
    if (!q || n <= 0 || m <= 0) return 0;
    q->n = n;
    q->m = m;
    q->flow = calloc((size_t)n * (size_t)m, sizeof(int));
    q->base = calloc((size_t)n * (size_t)m, sizeof(char));

    if (!q->flow || !q->base) {
        liberer_proposition(q);
        return 0;
    }
    return 1;
}

void init_proposition(Proposition *q, int n, int m)
{
    if (!q || !q->flow || !q->base) return;
    q->n = n;
    q->m = m;
    size_t taille = (size_t)n * (size_t)m;
    memset(q->flow, 0, taille * sizeof(int));
    memset(q->base, 0, taille * sizeof(char));
}

void liberer_proposition(Proposition *q)
{
    if (!q) return;
    free(q->flow);
    free(q->base);
    q->flow = NULL;
    q->base = NULL;
    q->n = 0;
    q->m = 0;
}

/* =========================================================================
   2. LECTURE ET AFFICHAGE
   ========================================================================= */

int lire_probleme(const char *fichier, Probleme *p)
{
    if (p == NULL || fichier == NULL)
        return 0;

    p->n = 0;
    p->m = 0;
    p->cost = NULL;
    p->prov = NULL;
    p->cmd  = NULL;

    FILE *f = fopen(fichier, "r");
    if (f == NULL) {
        fprintf(stderr, "Impossible d'ouvrir %s\n", fichier);
        return 0;
    }

    int n = 0, m = 0;
    if (fscanf(f, "%d%d", &n, &m) != 2 || n <= 0 || m <= 0) {
        fprintf(stderr, "Dimensions invalides dans %s\n", fichier);
        fclose(f);
        return 0;
    }

    if (!allouer_probleme(p, n, m)) {
        fprintf(stderr, "Erreur d'allocation memoire pour %s\n", fichier);
        fclose(f);
        return 0;
    }

    long long total_prov = 0, total_cmd = 0;

    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            if (fscanf(f, "%d", &p->cost[IDX(p->m, i, j)]) != 1)
                goto erreur;
        }
        if (fscanf(f, "%d", &p->prov[i]) != 1 || p->prov[i] < 0)
            goto erreur;
        total_prov += p->prov[i];
    }

    for (int j = 0; j < p->m; j++) {
        if (fscanf(f, "%d", &p->cmd[j]) != 1 || p->cmd[j] < 0)
            goto erreur;
        total_cmd += p->cmd[j];
    }

    if (total_prov != total_cmd) {
        fprintf(stderr, "Probleme non equilibre : %s\n", fichier);
        fclose(f);
        liberer_probleme(p);
        return 0;
    }

    char extra;
    if (fscanf(f, " %c", &extra) == 1 || ferror(f))
        goto erreur;

    fclose(f);
    return 1;

erreur:
    fprintf(stderr, "Format de probleme invalide : %s\n", fichier);
    fclose(f);
    liberer_probleme(p);
    return 0;
}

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
            size_t idx = IDX(p->m, i, j);
            if (q != NULL) {
                if (q->base[idx])
                    printf("%12d", q->flow[idx]);
                else
                    printf("%12s", "-");
            } else if (E != NULL && F != NULL) {
                long long potentiel = (long long)E[i] - F[j];
                if (marginal)
                    printf("%12lld", (long long)p->cost[idx] - potentiel);
                else
                    printf("%12lld", potentiel);
            } else {
                printf("%12d", p->cost[idx]);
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

/* =========================================================================
   3. ALGORITHMES INITIAUX (NORD-OUEST & BALAS-HAMMER)
   ========================================================================= */

void nord_ouest(const Probleme *p, Proposition *q)
{
    size_t nb_cases = (size_t)p->n * (size_t)p->m;
    memset(q->flow, 0, nb_cases * sizeof q->flow[0]);
    memset(q->base, 0, nb_cases * sizeof q->base[0]);

    int i = 0, j = 0;
    int provision_restante = p->prov[i];
    int commande_restante = p->cmd[j];

    while (i < p->n && j < p->m) {
        int quantite = provision_restante < commande_restante
                     ? provision_restante
                     : commande_restante;

        if (quantite > 0) {
            size_t k = IDX(p->m, i, j);
            q->flow[k] = quantite;
            q->base[k] = 1;
        }

        provision_restante -= quantite;
        commande_restante -= quantite;

        if (provision_restante == 0) {
            i++;
            if (i < p->n) provision_restante = p->prov[i];
        }
        if (commande_restante == 0) {
            j++;
            if (j < p->m) commande_restante = p->cmd[j];
        }
    }
}

static int penalite(const Probleme *p, int indice, int est_ligne,
                    const char *ligne_active, const char *colonne_active,
                    int *position_du_min)
{
    int plus_petit_cout = 2147483647;
    int deuxieme_plus_petit_cout = 2147483647;
    int nb_cases_actives = 0;
    int nb_cases_a_parcourir = est_ligne ? p->m : p->n;

    *position_du_min = -1;
    for (int position = 0; position < nb_cases_a_parcourir; position++) {
        if (est_ligne ? !colonne_active[position] : !ligne_active[position]) continue;

        int cout = est_ligne ? p->cost[IDX(p->m, indice, position)]
                             : p->cost[IDX(p->m, position, indice)];
        nb_cases_actives++;
        if (cout < plus_petit_cout) {
            deuxieme_plus_petit_cout = plus_petit_cout;
            plus_petit_cout = cout;
            *position_du_min = position;
        } else if (cout < deuxieme_plus_petit_cout) {
            deuxieme_plus_petit_cout = cout;
        }
    }
    if (nb_cases_actives < 2) return 0;
    return deuxieme_plus_petit_cout - plus_petit_cout;
}

static void afficher_etape(const Probleme *p, int etape, int penalite_max,
                           const char *ligne_active, const char *colonne_active,
                           const int *penalite_ligne, const int *penalite_colonne)
{
    if (!VERBOSE) return;

    int *couts_restants = malloc((size_t)p->n * (size_t)p->m * sizeof(int));
    if (!couts_restants) return;

    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            size_t idx = IDX(p->m, i, j);
            couts_restants[idx] = (ligne_active[i] && colonne_active[j]) ? p->cost[idx] : CASE_VIDE;
        }
    }

    char titre[96];
    snprintf(titre, sizeof titre, "Étape %d : coûts restants et pénalités", etape);
    print_table(titre, p->n, p->m, couts_restants, p->m,
                penalite_ligne, "Pénalité", penalite_colonne, "Pénalité");

    printf("Pénalité maximale = %d :", penalite_max);
    for (int i = 0; i < p->n; i++)
        if (ligne_active[i] && penalite_ligne[i] == penalite_max) printf(" ligne P%d", i + 1);
    for (int j = 0; j < p->m; j++)
        if (colonne_active[j] && penalite_colonne[j] == penalite_max) printf(" colonne C%d", j + 1);
    printf("\n");

    free(couts_restants);
}

void balas_hammer(const Probleme *p, Proposition *q)
{
    int n = p->n, m = p->m;
    int nb_lignes_actives = 0, nb_colonnes_actives = 0;

    init_proposition(q, n, m);

    int *provision_restante      = malloc((size_t)n * sizeof(int));
    int *commande_restante       = malloc((size_t)m * sizeof(int));
    char *ligne_active           = malloc((size_t)n * sizeof(char));
    char *colonne_active         = malloc((size_t)m * sizeof(char));
    int *penalite_ligne          = malloc((size_t)n * sizeof(int));
    int *penalite_colonne        = malloc((size_t)m * sizeof(int));
    int *colonne_du_min_de_ligne = malloc((size_t)n * sizeof(int));
    int *ligne_du_min_de_colonne = malloc((size_t)m * sizeof(int));

    if (!provision_restante || !commande_restante || !ligne_active || !colonne_active ||
        !penalite_ligne || !penalite_colonne || !colonne_du_min_de_ligne || !ligne_du_min_de_colonne) {
        free(provision_restante); free(commande_restante); free(ligne_active); free(colonne_active);
        free(penalite_ligne); free(penalite_colonne); free(colonne_du_min_de_ligne); free(ligne_du_min_de_colonne);
        return;
    }

    for (int i = 0; i < n; i++) {
        provision_restante[i] = p->prov[i];
        ligne_active[i] = provision_restante[i] > 0;
        nb_lignes_actives += ligne_active[i];
    }
    for (int j = 0; j < m; j++) {
        commande_restante[j] = p->cmd[j];
        colonne_active[j] = commande_restante[j] > 0;
        nb_colonnes_actives += colonne_active[j];
    }

    if (VERBOSE) printf("\n--- Algorithme de Balas-Hammer ---\n");
    int etape = 0;
    while (nb_lignes_actives > 0 && nb_colonnes_actives > 0) {
        etape++;

        int penalite_max = -1;
        for (int i = 0; i < n; i++) {
            penalite_ligne[i] = CASE_VIDE;
            if (!ligne_active[i]) continue;
            penalite_ligne[i] = penalite(p, i, 1, ligne_active, colonne_active, &colonne_du_min_de_ligne[i]);
            if (penalite_ligne[i] > penalite_max) penalite_max = penalite_ligne[i];
        }
        for (int j = 0; j < m; j++) {
            penalite_colonne[j] = CASE_VIDE;
            if (!colonne_active[j]) continue;
            penalite_colonne[j] = penalite(p, j, 0, ligne_active, colonne_active, &ligne_du_min_de_colonne[j]);
            if (penalite_colonne[j] > penalite_max) penalite_max = penalite_colonne[j];
        }

        afficher_etape(p, etape, penalite_max, ligne_active, colonne_active, penalite_ligne, penalite_colonne);

        int ligne_choisie = -1, colonne_choisie = -1;
        int cout_choisi = 2147483647, quantite_choisie = -1;

        for (int i = 0; i < n; i++) {
            if (!ligne_active[i] || penalite_ligne[i] != penalite_max) continue;
            int j = colonne_du_min_de_ligne[i];
            int c = p->cost[IDX(m, i, j)];
            int quantite_possible = provision_restante[i] < commande_restante[j]
                                  ? provision_restante[i] : commande_restante[j];
            if (c < cout_choisi ||
                (c == cout_choisi && quantite_possible > quantite_choisie)) {
                ligne_choisie = i;
                colonne_choisie = j;
                cout_choisi = c;
                quantite_choisie = quantite_possible;
            }
        }
        for (int j = 0; j < m; j++) {
            if (!colonne_active[j] || penalite_colonne[j] != penalite_max) continue;
            int i = ligne_du_min_de_colonne[j];
            int c = p->cost[IDX(m, i, j)];
            int quantite_possible = provision_restante[i] < commande_restante[j]
                                  ? provision_restante[i] : commande_restante[j];
            if (c < cout_choisi ||
                (c == cout_choisi && quantite_possible > quantite_choisie)) {
                ligne_choisie = i;
                colonne_choisie = j;
                cout_choisi = c;
                quantite_choisie = quantite_possible;
            }
        }

        int quantite = quantite_choisie;
        size_t idx = IDX(m, ligne_choisie, colonne_choisie);
        q->flow[idx] = quantite;
        q->base[idx] = 1;
        provision_restante[ligne_choisie] -= quantite;
        commande_restante[colonne_choisie] -= quantite;
        if (VERBOSE)
            printf("Arête choisie : (P%d,C%d), coût %d, quantité %d\n",
                   ligne_choisie + 1, colonne_choisie + 1, cout_choisi, quantite);

        if (provision_restante[ligne_choisie] == 0) {
            ligne_active[ligne_choisie] = 0;
            nb_lignes_actives--;
            if (VERBOSE) printf("  -> ligne P%d saturée\n", ligne_choisie + 1);
        }
        if (commande_restante[colonne_choisie] == 0) {
            colonne_active[colonne_choisie] = 0;
            nb_colonnes_actives--;
            if (VERBOSE) printf("  -> colonne C%d saturée\n", colonne_choisie + 1);
        }
    }

    free(provision_restante); free(commande_restante); free(ligne_active); free(colonne_active);
    free(penalite_ligne); free(penalite_colonne); free(colonne_du_min_de_ligne); free(ligne_du_min_de_colonne);
}

/* =========================================================================
   4. MARCHE-PIED ET RESOLUTION COMPLETE
   ========================================================================= */

long long cout_total(const Probleme *p, const Proposition *q)
{
    long long total = 0;
    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            size_t idx = IDX(p->m, i, j);
            total += (long long)p->cost[idx] * q->flow[idx];
        }
    }
    return total;
}

int detecter_cycle(const Proposition *q, int *cyc)
{
    int n = q->n, m = q->m, V = n + m;
    /* Un sommet peut être empilé plusieurs fois (une fois par voisin qui le découvre) :
       la pile doit pouvoir contenir V + 2 x (nombre d'arêtes) éléments. */
    size_t nb_aretes = 0;
    for (size_t k = 0; k < (size_t)n * (size_t)m; k++) nb_aretes += (q->base[k] != 0);
    int *parent = malloc((size_t)V * sizeof(int));
    int *pile   = malloc(((size_t)V + 2 * nb_aretes) * sizeof(int));
    char *etat  = calloc((size_t)V, sizeof(char));
    if (!parent || !pile || !etat) {
        free(parent); free(pile); free(etat);
        return 0;
    }

    int len = 0;
    for (int start = 0; start < V && len == 0; start++) {
        if (etat[start] != 0) continue;
        int top = 0;
        pile[top++] = start;
        parent[start] = -1;

        while (top > 0 && len == 0) {
            int u = pile[top - 1];
            if (etat[u] == 0) {
                etat[u] = 1;
                if (u < n) {
                    for (int j = 0; j < m && len == 0; j++) {
                        if (!q->base[IDX(m, u, j)]) continue;
                        int v = n + j;
                        if (v == parent[u]) continue;
                        if (etat[v] == 1) {
                            int cur = u;
                            while (cur != v && cur != -1) {
                                cyc[len++] = cur;
                                cur = parent[cur];
                            }
                            cyc[len++] = v;
                        } else if (etat[v] == 0) {
                            parent[v] = u;
                            pile[top++] = v;
                        }
                    }
                } else {
                    int j = u - n;
                    for (int i = 0; i < n && len == 0; i++) {
                        if (!q->base[IDX(m, i, j)]) continue;
                        int v = i;
                        if (v == parent[u]) continue;
                        if (etat[v] == 1) {
                            int cur = u;
                            while (cur != v && cur != -1) {
                                cyc[len++] = cur;
                                cur = parent[cur];
                            }
                            cyc[len++] = v;
                        } else if (etat[v] == 0) {
                            parent[v] = u;
                            pile[top++] = v;
                        }
                    }
                }
            } else {
                etat[u] = 2;
                top--;
            }
        }
    }

    free(parent); free(pile); free(etat);
    return len;
}

static void supprimer_cycles(const Probleme *p, Proposition *q, int entree_i, int entree_j)
{
    int V = p->n + p->m;
    int *cyc = malloc((size_t)V * sizeof(int));
    if (!cyc) return;
    int a_des_cycles = 0;

    int len;
    while ((len = detecter_cycle(q, cyc)) > 0) {
        a_des_cycles = 1;
        if (VERBOSE) {
            printf("Cycle détecté (longueur %d) : ", len);
            for (int k = 0; k < len; k++) {
                int u = cyc[k];
                if (u < p->n) printf("P%d - ", u + 1);
                else printf("C%d - ", u - p->n + 1);
            }
            if (cyc[0] < p->n) printf("P%d\n", cyc[0] + 1);
            else printf("C%d\n", cyc[0] - p->n + 1);
        }

        /* Ancrer step = 0 sur l'arête nouvellement entrée (entree_i, entree_j) */
        int idx_zero = 0;
        for (int k = 0; k < len; k++) {
            int u = cyc[k], v = cyc[(k + 1) % len];
            int i = (u < p->n) ? u : v;
            int j = (u < p->n) ? (v - p->n) : (u - p->n);
            if ((i == entree_i && j == entree_j) ||
                (entree_i == -1 && q->flow[IDX(p->m, i, j)] == 0)) {
                idx_zero = k;
                break;
            }
        }

        int delta = 2147483647;
        int min_i = -1, min_j = -1;
        for (int step = 1; step < len; step += 2) {
            int k = (idx_zero + step) % len;
            int u = cyc[k], v = cyc[(k + 1) % len];
            int i = (u < p->n) ? u : v;
            int j = (u < p->n) ? (v - p->n) : (u - p->n);
            int f = q->flow[IDX(p->m, i, j)];
            if (f < delta || (f == delta && (i < min_i || (i == min_i && j < min_j)))) {
                delta = f;
                min_i = i;
                min_j = j;
            }
        }

        for (int step = 0; step < len; step++) {
            int k = (idx_zero + step) % len;
            int u = cyc[k], v = cyc[(k + 1) % len];
            int i = (u < p->n) ? u : v;
            int j = (u < p->n) ? (v - p->n) : (u - p->n);
            size_t idx = IDX(p->m, i, j);
            if (step % 2 == 0) q->flow[idx] += delta;
            else               q->flow[idx] -= delta;
        }

        q->base[IDX(p->m, min_i, min_j)] = 0;
        q->flow[IDX(p->m, min_i, min_j)] = 0;
        if (VERBOSE)
            printf("  -> Delta = %d, arête (P%d,C%d) retirée de la base.\n",
                   delta, min_i + 1, min_j + 1);
    }
    if (VERBOSE && !a_des_cycles) {
        printf("Graphe acyclique (aucun cycle détecté).\n");
    }
    free(cyc);
}
int composantes(const Proposition *q, int *comp, int *file)
{
    int n = q->n, m = q->m, V = n + m;
    for (int u = 0; u < V; u++) comp[u] = -1;
    int nb_comp = 0;

    for (int start = 0; start < V; start++) {
        if (comp[start] != -1) continue;
        comp[start] = nb_comp;
        int tete = 0, queue = 0;
        file[queue++] = start;

        while (tete < queue) {
            int u = file[tete++];
            if (u < n) {
                for (int j = 0; j < m; j++) {
                    if (q->base[IDX(m, u, j)] && comp[n + j] == -1) {
                        comp[n + j] = nb_comp;
                        file[queue++] = n + j;
                    }
                }
            } else {
                int j = u - n;
                for (int i = 0; i < n; i++) {
                    if (q->base[IDX(m, i, j)] && comp[i] == -1) {
                        comp[i] = nb_comp;
                        file[queue++] = i;
                    }
                }
            }
        }
        nb_comp++;
    }
    return nb_comp;
}

/* Ajout d'arêtes de flux nul pour obtenir un arbre couvrant (n + m - 1 arêtes) */
static void completer_connexite(const Probleme *p, Proposition *q)
{
    int n = p->n, m = p->m, V = n + m;
    int *comp = malloc((size_t)V * sizeof(int));
    int *file = malloc((size_t)V * sizeof(int));
    if (!comp || !file) {
        free(comp); free(file);
        return;
    }
    int etait_non_connexe = 0;
    int nb_comp;
    while ((nb_comp = composantes(q, comp, file)) > 1) {
        etait_non_connexe = 1;
        if (VERBOSE) {
            printf("Graphe non connexe (%d sous-graphes) :\n", nb_comp);
            for (int c = 0; c < nb_comp; c++) {
                printf("  Sous-graphe %d : { ", c + 1);
                for (int i = 0; i < n; i++)
                    if (comp[i] == c) printf("P%d ", i + 1);
                for (int j = 0; j < m; j++)
                    if (comp[n + j] == c) printf("C%d ", j + 1);
                printf("}\n");
            }
        }

        int best_i = -1, best_j = -1, best_cost = 2147483647;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < m; j++) {
                if (!q->base[IDX(m, i, j)] && comp[i] != comp[n + j]) {
                    int c = p->cost[IDX(m, i, j)];
                    if (c < best_cost) {
                        best_cost = c;
                        best_i = i;
                        best_j = j;
                    }
                }
            }
        }
        if (best_i == -1) break;
        size_t idx = IDX(m, best_i, best_j);
        q->base[idx] = 1;
        q->flow[idx] = 0;
        if (VERBOSE)
            printf("  -> Ajout de l'arête dégénérée (P%d,C%d) de coût %d et de flux 0.\n",
                   best_i + 1, best_j + 1, best_cost);
    }
    if (VERBOSE && !etait_non_connexe) {
        printf("Graphe connexe (1 seule composante connexe).\n");
    }
    free(comp); free(file);
}
void calculer_potentiels(const Probleme *p, const Proposition *q,
                         int *E, int *F, char *seen, int *file)
{
    int n = p->n, m = p->m, V = n + m;
    memset(seen, 0, (size_t)V);
    seen[0] = 1;
    E[0] = 0;
    int tete = 0, queue = 0;
    file[queue++] = 0;

    while (tete < queue) {
        int u = file[tete++];
        if (u < n) {
            for (int j = 0; j < m; j++) {
                if (q->base[IDX(m, u, j)] && !seen[n + j]) {
                    F[j] = E[u] - p->cost[IDX(m, u, j)];
                    seen[n + j] = 1;
                    file[queue++] = n + j;
                }
            }
        } else {
            int j = u - n;
            for (int i = 0; i < n; i++) {
                if (q->base[IDX(m, i, j)] && !seen[i]) {
                    E[i] = F[j] + p->cost[IDX(m, i, j)];
                    seen[i] = 1;
                    file[queue++] = i;
                }
            }
        }
    }
}

static int meilleure_arete(const Probleme *p, const Proposition *q,
                           const int *E, const int *F, int *bi, int *bj, int bland)
{
    int meilleur = 0;
    *bi = -1;
    *bj = -1;
    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            size_t idx = IDX(p->m, i, j);
            if (q->base[idx]) continue;
            int marginal = p->cost[idx] - (E[i] - F[j]);
            if (marginal < 0) {
                if (bland) {
                    *bi = i;
                    *bj = j;
                    return marginal;
                }
                if (marginal < meilleur) {
                    meilleur = marginal;
                    *bi = i;
                    *bj = j;
                }
            }
        }
    }
    return meilleur;
}

long long marche_pied(const Probleme *p, Proposition *q, int *iters)
{
    int n = p->n, m = p->m, V = n + m;
    int *E     = malloc((size_t)n * sizeof(int));
    int *F     = malloc((size_t)m * sizeof(int));
    int *file  = malloc((size_t)V * sizeof(int));
    char *seen = malloc((size_t)V * sizeof(char));

    if (!E || !F || !file || !seen) {
        free(E); free(F); free(file); free(seen);
        return -1;
    }

    int it = 0;
    int bi = -1, bj = -1;
    long long meilleur_cout = cout_total(p, q);
    int iterations_sans_progres = 0;
    while (it < MAXIT) {
        it++;
        if (VERBOSE) {
            printf("\n\t Itération %d \n", it);
            afficher_proposition(p, q, "Proposition de transport");
            printf("\nCoût total de la proposition : %lld\n", cout_total(p, q));
            int pos = 0;
            for (int i = 0; i < n; i++)
                for (int j = 0; j < m; j++)
                    if (q->base[IDX(m, i, j)] && q->flow[IDX(m, i, j)] > 0) pos++;
            if (pos < V - 1)
                printf("Proposition dégénérée : %d arêtes à flux positif pour %d attendues (n+m-1).\n", pos, V - 1);
            else
                printf("Proposition non dégénérée (%d arêtes à flux positif).\n", pos);
        }
        supprimer_cycles(p, q, bi, bj);
        completer_connexite(p, q);

        calculer_potentiels(p, q, E, F, seen, file);
        if (VERBOSE) {
            printf("\nPotentiels par sommet :\n  ");
            for (int i = 0; i < n; i++) printf("E(P%d)=%d  ", i + 1, E[i]);
            printf("\n  ");
            for (int j = 0; j < m; j++) printf("E(C%d)=%d  ", j + 1, F[j]);
            printf("\n");
            afficher_potentiels(p, E, F);
            afficher_marginaux(p, E, F);
        }


        /* Anti-cyclage : règle de Bland seulement si le coût stagne depuis V itérations */
        long long cout_actuel = cout_total(p, q);
        if (cout_actuel < meilleur_cout) {
            meilleur_cout = cout_actuel;
            iterations_sans_progres = 0;
        } else {
            iterations_sans_progres++;
        }
        int bland = (iterations_sans_progres > V);
        int marginal = meilleure_arete(p, q, E, F, &bi, &bj, bland);
        if (bi < 0) {
            if (VERBOSE) printf("\nTous les coûts marginaux sont >= 0 : la proposition est OPTIMALE.\n");
            break;
        }
        if (VERBOSE)
            printf("\nMeilleure arête améliorante : (P%d,C%d), coût marginal %d. Ajout à la proposition.\n",
                   bi + 1, bj + 1, marginal);
        size_t idx = IDX(m, bi, bj);
        q->base[idx] = 1;
        q->flow[idx] = 0;
    }

    if (it >= MAXIT) fprintf(stderr, "ATTENTION : nombre maximal d'itérations atteint\n");
    if (iters) *iters = it;

    long long res = cout_total(p, q);
    free(E); free(F); free(file); free(seen);
    return res;
}

long long resoudre_probleme(const Probleme *p, int algo)
{
    Proposition q;
    if (!allouer_proposition(&q, p->n, p->m)) {
        fprintf(stderr, "Erreur d'allocation memoire.\n");
        return -1;
    }
    afficher_couts(p);

    if (algo == 0) {
        printf("\n\t Proposition initiale : algorithme du Nord-Ouest \n");
        nord_ouest(p, &q);
    } else {
        printf("\n\t Proposition initiale : algorithme de Balas-Hammer \n");
        balas_hammer(p, &q);
    }

    afficher_proposition(p, &q, "Proposition initiale");
    printf("\nCoût total de la proposition initiale : %lld\n", cout_total(p, &q));

    int it = 0;
    long long c = marche_pied(p, &q, &it);

    printf("\n\t RÉSULTAT \n");
    afficher_proposition(p, &q, "Proposition de transport optimale");
    printf("\nCoût total optimal : %lld   (%d itération(s) du marche-pied)\n", c, it);

    liberer_proposition(&q);
    return c;
}

/**/

void generer_probleme(Probleme *p, int n)
{
    if (n <= 0 || !allouer_probleme(p, n, n)) {
        return;
    }

    for (int i = 0; i < n; i++) {
        p->prov[i] = 0;
        p->cmd[i] = 0;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            p->cost[IDX(p->m, i, j)] = 1 + rand() % 100;
            int quantite = 1 + rand() % 100;
            p->prov[i] += quantite;
            p->cmd[j] += quantite;
        }
    }
}