#include "../src/transport.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void nord_ouest(const Probleme *p, Proposition *q)
{
    size_t nb_cases = (size_t)p->n * (size_t)p->m;

    /* La proposition est déjà allouée aux dimensions du problème. */
    memset(q->flow, 0, nb_cases * sizeof q->flow[0]);
    memset(q->base, 0, nb_cases * sizeof q->base[0]);

    int i = 0;
    int j = 0;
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
            if (i < p->n) {
                provision_restante = p->prov[i];
            }
        }

        if (commande_restante == 0) {
            j++;
            if (j < p->m) {
                commande_restante = p->cmd[j];
            }
        }
    }
}

long long cout_total(const Probleme *p, const Proposition *q)
{
    long long total = 0;

    for (int i = 0; i < p->n; i++) {
        for (int j = 0; j < p->m; j++) {
            size_t k = IDX(p->m, i, j);
            total += (long long)p->cost[k] * q->flow[k];
        }
    }

    return total;
}

void generer_probleme(Probleme *p, int n)
{
    /* p doit être initialisé à {0} avant l'appel. */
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

            /* Une même quantité alimente la provision et la commande. */
            int quantite = 1 + rand() % 100;
            p->prov[i] += quantite;
            p->cmd[j] += quantite;
        }
    }
}

static double duree_secondes(clock_t debut, clock_t fin)
{
    return ((double)fin - (double)debut) / CLOCKS_PER_SEC;
}

int etude_complexite(int R, const int *tailles, int nb_tailles)
{
    if (R <= 0 || tailles == NULL || nb_tailles <= 0) {
        return 0;
    }

    for (int k = 0; k < nb_tailles; k++) {
        if (tailles[k] <= 0) {
            return 0;
        }
    }

    FILE *csv = fopen("complexite.csv", "w");
    if (csv == NULL) {
        perror("complexite.csv");
        return 0;
    }

    fprintf(csv,
            "n,essai,theta_no_s,theta_bh_s,t_no_s,t_bh_s,"
            "total_no_s,total_bh_s,rapport_no_bh\n");

    int ancien_verbose = VERBOSE;
    int succes = 1;
    VERBOSE = 0;

    for (int k = 0; k < nb_tailles && succes; k++) {
        int n = tailles[k];

        for (int essai = 0; essai < R; essai++) {
            Probleme p = {0};
            Proposition q = {0};

            generer_probleme(&p, n);
            if (p.cost == NULL || p.prov == NULL || p.cmd == NULL ||
                !allouer_proposition(&q, n, n)) {
                fprintf(stderr, "Allocation impossible pour n = %d.\n", n);
                liberer_proposition(&q);
                liberer_probleme(&p);
                succes = 0;
                break;
            }

            clock_t debut_no = clock();
            nord_ouest(&p, &q);
            clock_t fin_no = clock();
            marche_pied(&p, &q, NULL);
            clock_t fin_marche_no = clock();

            clock_t debut_bh = clock();
            balas_hammer(&p, &q);
            clock_t fin_bh = clock();
            marche_pied(&p, &q, NULL);
            clock_t fin_marche_bh = clock();

            liberer_proposition(&q);
            liberer_probleme(&p);

            if (debut_no == (clock_t)-1 || fin_no == (clock_t)-1 ||
                fin_marche_no == (clock_t)-1 ||
                debut_bh == (clock_t)-1 || fin_bh == (clock_t)-1 ||
                fin_marche_bh == (clock_t)-1) {
                fprintf(stderr, "Chronometrage impossible pour n = %d.\n", n);
                succes = 0;
                break;
            }

            double theta_no = duree_secondes(debut_no, fin_no);
            double theta_bh = duree_secondes(debut_bh, fin_bh);
            double t_no = duree_secondes(fin_no, fin_marche_no);
            double t_bh = duree_secondes(fin_bh, fin_marche_bh);
            double total_no = theta_no + t_no;
            double total_bh = theta_bh + t_bh;

            fprintf(csv, "%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,",
                    n, essai + 1, theta_no, theta_bh, t_no, t_bh,
                    total_no, total_bh);

            if (total_bh > 0.0) {
                fprintf(csv, "%.9f", total_no / total_bh);
            }

            fputc('\n', csv);
        }
    }

    VERBOSE = ancien_verbose;
    if (ferror(csv)) {
        succes = 0;
    }
    if (fclose(csv) != 0) {
        succes = 0;
    }

    return succes;
}