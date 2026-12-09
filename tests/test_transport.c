#include "../src/transport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

int VERBOSE = 0;

// Initialisation utilisee uniquement pour les tests
void init_proposition(Proposition *q, int n, int m)
{
    memset(q, 0, sizeof(*q));
    q->n = n;
    q->m = m;
}

// Fonctions externes non testees ici
void balas_hammer(const Probleme *p, Proposition *q)
{
    (void)p;
    (void)q;
    abort();
}

int marche_pied(const Probleme *p, Proposition *q, int *iters)
{
    (void)p;
    (void)q;
    (void)iters;
    abort();
}

// Programme de test
int main(void)
{
    static Probleme p;
    static Proposition q;

    p.n = 3;
    p.m = 3;

    int couts[3][3] = {
        {5, 7, 8},
        {6, 8, 5},
        {6, 7, 7}
    };

    int provisions[] = {25, 25, 25};
    int commandes[] = {35, 20, 20};

    for (int i = 0; i < 3; i++)
    {
        p.prov[i] = provisions[i];
        p.cmd[i] = commandes[i];

        for (int j = 0; j < 3; j++)
        {
            p.cost[i][j] = couts[i][j];
        }
    }

    // TEST 1 : Nord-Ouest
    nord_ouest(&p, &q);

    printf("Proposition Nord-Ouest :\n");

    for (int i = 0; i < p.n; i++)
    {
        for (int j = 0; j < p.m; j++)
        {
            printf("%5d", q.flow[i][j]);
        }
        printf("\n");
    }

    assert(q.flow[0][0] == 25);
    assert(q.flow[1][0] == 10);
    assert(q.flow[1][1] == 15);
    assert(q.flow[2][1] == 5);
    assert(q.flow[2][2] == 20);

    printf("TEST 1 : Nord-Ouest OK\n");

    // TEST 2 : Cout total
    int total = cout_total(&p, &q);

    printf("Cout total : %d\n", total);
    assert(total == 480);

    printf("TEST 2 : Cout total OK\n");

    // TEST 3 : Generation aleatoire
    srand(42);

    generer_probleme(&p, 10);

    int somme_prov = 0;
    int somme_cmd = 0;

    for (int i = 0; i < p.n; i++)
    {
        somme_prov += p.prov[i];
        somme_cmd += p.cmd[i];

        for (int j = 0; j < p.m; j++)
        {
            assert(p.cost[i][j] >= 1);
            assert(p.cost[i][j] <= 100);
        }
    }

    printf("Total provisions : %d\n", somme_prov);
    printf("Total commandes : %d\n", somme_cmd);

    assert(somme_prov == somme_cmd);

    printf("TEST 3 : Generation aleatoire OK\n");

    printf("\nTOUS LES TESTS ONT REUSSI !\n");

    return 0;
}