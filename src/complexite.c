#include "transport.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Génération d'un problème de transport équilibré
void generer_probleme(Probleme *p, int n)
{
    p->n = n;
    p->m = n;

    // Initialisation des provisions et commandes
    for (int i = 0; i < n; i++)
    {
        p->prov[i] = 0;
        p->cmd[i] = 0;
    }

    // Génération de la matrice des coûts
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            p->cost[i][j] = rand() % 100 + 1;
        }
    }

    // Génération des provisions et commandes
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            int temp = rand() % 100 + 1;

            p->prov[i] += temp;
            p->cmd[j] += temp;
        }
    }
}
// Mesure du temps en secondes
static double maintenant(void)
{
    return (double)clock() / CLOCKS_PER_SEC;
}

// Etude de la complexite
int etude_complexite(int R, const int *tailles, int nb_tailles)
{
    static Probleme p;
    static Proposition q;

    // Verification des parametres
    if (R <= 0 || tailles == NULL || nb_tailles <= 0)
        return 0;

    for (int k = 0; k < nb_tailles; k++)
    {
        if (tailles[k] <= 0 || tailles[k] > MAX)
        {
            printf("Taille non valide : %d\n", tailles[k]);
            return 0;
        }
    }

    FILE *fichier = fopen("complexite.csv", "w");

    if (fichier == NULL)
    {
        printf("Erreur lors de la creation du fichier CSV.\n");
        return 0;
    }

    // Entete du fichier CSV
    fprintf(fichier,
            "n,essai,theta_no,theta_bh,t_no,t_bh,"
            "total_no,total_bh,ratio\n");

    // Desactivation des affichages
    int ancien_verbose = VERBOSE;
    VERBOSE = 0;

    for (int k = 0; k < nb_tailles; k++)
    {
        int n = tailles[k];

        for (int r = 0; r < R; r++)
        {
            double debut;
            double theta_no, theta_bh;
            double t_no, t_bh;
            int iterations;

            // Generation du probleme
            generer_probleme(&p, n);

            // Mesure du Nord-Ouest
            init_proposition(&q, n, n);

            debut = maintenant();
            nord_ouest(&p, &q);
            theta_no = maintenant() - debut;

            // Marche-pied apres Nord-Ouest
            debut = maintenant();
            marche_pied(&p, &q, &iterations);
            t_no = maintenant() - debut;

            // Mesure de Balas-Hammer
            init_proposition(&q, n, n);

            debut = maintenant();
            balas_hammer(&p, &q);
            theta_bh = maintenant() - debut;

            // Marche-pied apres Balas-Hammer
            debut = maintenant();
            marche_pied(&p, &q, &iterations);
            t_bh = maintenant() - debut;

            // Calcul des temps totaux
            double total_no = theta_no + t_no;
            double total_bh = theta_bh + t_bh;

            // Enregistrement des resultats
            fprintf(fichier,
                    "%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,",
                    n, r + 1, theta_no, theta_bh,
                    t_no, t_bh, total_no, total_bh);

            if (total_bh > 0)
                fprintf(fichier, "%.9f\n", total_no / total_bh);
            else
                fprintf(fichier, "\n");
        }

        printf("Taille %d : %d essais termines.\n", n, R);
    }

    fclose(fichier);

    // Restauration des affichages
    VERBOSE = ancien_verbose;

    printf("Fichier complexite.csv cree avec succes.\n");

    return 1;
}