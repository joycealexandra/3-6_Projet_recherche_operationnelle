#include "transport.h"
#include <time.h>
/* Potentiels : E(Pi) - E(Cj) = a(i,j) sur les arêtes du graphe, E(P1) = 0. */
void calculer_potentiels(const Probleme *p, const Proposition *q,
                                int *E, int *F, char *seen, int *file) {
    int n = p->n, m = p->m, V = n + m;
    memset(seen, 0, (size_t)V);
    seen[0] = 1; E[0] = 0;
    int tete = 0, queue = 0;
    file[queue++] = 0;
    while (tete < queue) {
        int u = file[tete++];
        if (u < n) {
            for (int j = 0; j < m; j++)
                if (q->base[u][j] && !seen[n + j]) { F[j] = E[u] - p->cost[u][j]; seen[n + j] = 1; file[queue++] = n + j; }
        } else {
            int j = u - n;
            for (int i = 0; i < n; i++)
                if (q->base[i][j] && !seen[i]) { E[i] = F[j] + p->cost[i][j]; seen[i] = 1; file[queue++] = i; }
        }
    }
}
/* ------------------------------------------------------------------ */
static char banned[MAX][MAX];
static int fixI[2 * MAX], fixJ[2 * MAX], nfix = 0;

int meilleure_arete(const Probleme *p, const Proposition *q,
                    const int *E, const int *F, int *bi, int *bj) {
    int meilleur = 0;
    *bi = -1; *bj = -1;
    for (int i = 0; i < p->n; i++)
        for (int j = 0; j < p->m; j++) {
            if (q->base[i][j]) continue;
            int marginal = p->cost[i][j] - (E[i] - F[j]);
            if (marginal < meilleur) { meilleur = marginal; *bi = i; *bj = j; }
        }
    return meilleur;
}
long long cout_total(const Probleme *p, const Proposition *q)
{
    long long total = 0;

    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            total += (long long)p->cost[i][j] * q->flow[i][j];
        }
    }

    return total;
}
int marche_pied(const Probleme *p, Proposition *q, int *iters) {
    int n = p->n, m = p->m, V = n + m;
    int E[MAX], F[MAX], file[2 * MAX];
    char seen[2 * MAX];
    int it = 0;

    for (int i = 0; i < n; i++) memset(banned[i], 0, (size_t)m);
    nfix = 0;

    while (it < MAXIT) {
        it++;
        if (VERBOSE) {
            printf("\n==================== Itération %d ====================\n", it);
            afficher_proposition(p, q, "Proposition de transport");
            printf("\nCoût total de la proposition : %d\n", cout_total(p, q));
            int pos = 0;
            for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) if (q->base[i][j] && q->flow[i][j] > 0) pos++;
            if (pos < V - 1)
                printf("Proposition dégénérée : %d arêtes à flux positif pour %d attendues (n+m-1).\n", pos, V - 1);
            else
                printf("Proposition non dégénérée (%d arêtes à flux positif).\n", pos);
        }

        supprimer_cycles(p, q);         /* membre 4 */
        completer_connexite(p, q);      /* membre 5 */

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
        if (bi < 0) {                   /* critère d'arrêt : tous les marginaux >= 0 */
            if (VERBOSE) printf("\nTous les coûts marginaux sont >= 0 : la proposition est OPTIMALE.\n");
            break;
        }
        if (VERBOSE) printf("\nMeilleure arête améliorante : (P%d,C%d), coût marginal %d. Ajout à la proposition.\n",
                            bi + 1, bj + 1, marginal);
        q->base[bi][bj] = 1; q->flow[bi][bj] = 0;
    }
    if (it >= MAXIT) fprintf(stderr, "ATTENTION : nombre maximal d'itérations atteint\n");
    if (iters) *iters = it;
    return cout_total(p, q);
}
/*  Résolution complète d'un problème (trace)                          */
/* ------------------------------------------------------------------ */
int resoudre_probleme(const Probleme *p, int algo) {
    static Proposition q;
    init_proposition(&q, p->n, p->m);
    if (algo == 0) {
        printf("\n########## Proposition initiale : algorithme du Nord-Ouest ##########\n");
        nord_ouest(p, &q);
    } else {
        printf("\n########## Proposition initiale : algorithme de Balas-Hammer ##########");
        balas_hammer(p, &q);
    }
    afficher_proposition(p, &q, "Proposition initiale");
    printf("\nCoût total de la proposition initiale : %d\n", cout_total(p, &q));
    int it;
    int c = marche_pied(p, &q, &it);
    printf("\n########## RÉSULTAT ##########\n");
    afficher_proposition(p, &q, "Proposition de transport optimale");
    printf("\nCoût total optimal : %d   (%d itération(s) du marche-pied)\n", c, it);
    return c;
}


static double maintenant(void) {
    return (double)clock() / CLOCKS_PER_SEC;
}
