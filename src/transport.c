#include "../src/transport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXIT 50000

int VERBOSE = 1;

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

/* Détection d'un cycle par DFS dans le graphe biparti des arêtes de base.
   cyc stocke les sommets du cycle (0..n-1 pour Pi, n..n+m-1 pour Cj).
   Retourne la longueur du cycle (>= 4) ou 0 s'il n'y a pas de cycle. */
int detecter_cycle(const Proposition *q, int *cyc)
{
    int n = q->n, m = q->m, V = n + m;
    int *parent = malloc((size_t)V * sizeof(int));
    int *pile   = malloc((size_t)V * sizeof(int));
    char *etat  = calloc((size_t)V, sizeof(char)); /* 0: non vu, 1: en cours, 2: fini */
    if (!parent || !pile || !etat) {
        free(parent);
        free(pile);
        free(etat);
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

    free(parent);
    free(pile);
    free(etat);
    return len;
}

/* Maximisation sur le cycle détecté et suppression de l'arête minimale */
static void supprimer_cycles(const Probleme *p, Proposition *q)
{
    int V = p->n + p->m;
    int *cyc = malloc((size_t)V * sizeof(int));
    if (!cyc) return;

    int len;
    while ((len = detecter_cycle(q, cyc)) > 0) {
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

        /* Repérage de l'arête entrante (flux nul) pour orienter les signes (+ / -) */
        int idx_zero = 0;
        for (int k = 0; k < len; k++) {
            int u = cyc[k], v = cyc[(k + 1) % len];
            int i = (u < p->n) ? u : v;
            int j = (u < p->n) ? (v - p->n) : (u - p->n);
            if (q->flow[IDX(p->m, i, j)] == 0) {
                idx_zero = k;
                break;
            }
        }

        /* Les arêtes à distance impaire de idx_zero subissent -delta */
        int delta = 2147483647;
        int min_i = -1, min_j = -1;
        for (int step = 1; step < len; step += 2) {
            int k = (idx_zero + step) % len;
            int u = cyc[k], v = cyc[(k + 1) % len];
            int i = (u < p->n) ? u : v;
            int j = (u < p->n) ? (v - p->n) : (u - p->n);
            int f = q->flow[IDX(p->m, i, j)];
            if (f < delta) {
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

    free(cyc);
}

/* Calcul des composantes connexes du graphe des arêtes de base */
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
        free(comp);
        free(file);
        return;
    }

    while (composantes(q, comp, file) > 1) {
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
            printf("Graphe non connexe : ajout de l'arête dégénérée (P%d,C%d) de flux 0.\n",
                   best_i + 1, best_j + 1);
    }

    free(comp);
    free(file);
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
                           const int *E, const int *F, int *bi, int *bj)
{
    int meilleur = 0;
    *bi = -1;
    *bj = -1;
    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            size_t idx = IDX(p->m, i, j);
            if (q->base[idx]) continue;
            int marginal = p->cost[idx] - (E[i] - F[j]);
            if (marginal < meilleur) {
                meilleur = marginal;
                *bi = i;
                *bj = j;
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
        free(E);
        free(F);
        free(file);
        free(seen);
        return -1;
    }

    int it = 0;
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

        supprimer_cycles(p, q);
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

        int bi, bj;
        int marginal = meilleure_arete(p, q, E, F, &bi, &bj);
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
    free(E);
    free(F);
    free(file);
    free(seen);
    return res;
}

long long resoudre_probleme(const Probleme *p, int algo)
{
    Proposition q;
    if (!allouer_proposition(&q, p->n, p->m)) {
        fprintf(stderr, "Erreur d'allocation memoire.\n");
        return -1;
    }

    if (algo == 0) {
        printf("\n########## Proposition initiale : algorithme du Nord-Ouest ##########\n");
        nord_ouest(p, &q);
    } else {
        printf("\n########## Proposition initiale : algorithme de Balas-Hammer ##########\n");
        balas_hammer(p, &q);
    }

    afficher_proposition(p, &q, "Proposition initiale");
    printf("\nCoût total de la proposition initiale : %lld\n", cout_total(p, &q));

    int it = 0;
    long long c = marche_pied(p, &q, &it);

    printf("\n########## RÉSULTAT ##########\n");
    afficher_proposition(p, &q, "Proposition de transport optimale");
    printf("\nCoût total optimal : %lld   (%d itération(s) du marche-pied)\n", c, it);

    liberer_proposition(&q);
    return c;
}