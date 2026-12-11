//
// Created by HP on 10/12/2026.
//
#include "../src/transport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
int main(void)
{
    /* Tailles demandées par le sujet pour l'étude expérimentale */
    const int tailles[] = {10, 40, 100, 400, 1000};
    int nb_tailles = (int)(sizeof(tailles) / sizeof(tailles[0]));
    int R = 100; /* Nombre de répétitions par taille (à ajuster selon la puissance du PC) */

    srand((unsigned int)time(NULL));

    printf("=== GROUPE NEW 3 - EQUIPE 6 | ETUDE DE COMPLEXITE ===\n");
    printf("Tailles testees : ");
    for (int i = 0; i < nb_tailles; i++) {
        printf("%d%s", tailles[i], (i + 1 < nb_tailles) ? ", " : "\n");
    }
    printf("Repetitions par taille (R) : %d\n", R);
    printf("Calcul en cours (cela peut prendre quelques minutes pour n = 1000)...\n");

    if (!etude_complexite(R, tailles, nb_tailles)) {
        fprintf(stderr, "Erreur lors de l'execution de l'etude de complexite.\n");
        return EXIT_FAILURE;
    }

    printf("Succes : donnees exportees dans complexite.csv\n");
    return EXIT_SUCCESS;
}