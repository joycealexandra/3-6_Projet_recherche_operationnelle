#include "../src/transport.h"
#include <stdio.h>
#include <stdlib.h>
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
// Test de degenerescence
int est_degeneree(const Proposition *q)
{
    int pos = 0;

    for (int i = 0; i < q->n; i++)
    {
        for (int j = 0; j < q->m; j++)
        {
            size_t k = IDX(q->m, i, j);

            if (q->base[k] && q->flow[k] > 0)
                pos++;
        }
    }

    return pos < q->n + q->m - 1;
}
