/* Test autonome : compiler ce fichier seul, sans ajouter transport.c
   a la commande, car il est inclus pour tester completer_connexite (static). */
#include <assert.h>
#include <stdio.h>
#include "../src/transport.c"

static int nombre_aretes(const Proposition *q, int positives)
{
    int total = 0;
    for (int i = 0; i < q->n; i++)
        for (int j = 0; j < q->m; j++) {
            size_t k = IDX(q->m, i, j);
            if (q->base[k] && (!positives || q->flow[k] > 0)) total++;
        }
    return total;
}

int main(void)
{
    /* Trois composantes : (P1,C1), (P2,C2), (P3,C3).
       Les deux aretes de liaison minimales coutent 1 et 2. */
    int couts[] = {10, 1, 8, 7, 10, 2, 6, 9, 10};
    int provisions[] = {10, 20, 30};
    int commandes[] = {10, 20, 30};
    int flux[] = {10, 0, 0, 0, 20, 0, 0, 0, 30};
    char base[] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    Probleme p = {3, 3, couts, provisions, commandes};
    Proposition q = {3, 3, flux, base};
    int comp[6], file[6];
    VERBOSE = 0;

    assert(composantes(&q, comp, file) == 3);
    assert(comp[0] == comp[3] && comp[1] == comp[4]);
    assert(comp[2] == comp[5] && comp[0] != comp[1]);
    assert(nombre_aretes(&q, 1) < q.n + q.m - 1);
    puts("OK : composantes et degenerescence initiale");

    completer_connexite(&p, &q);
    assert(composantes(&q, comp, file) == 1);
    assert(nombre_aretes(&q, 0) == q.n + q.m - 1);
    assert(q.base[IDX(3, 0, 1)] && q.base[IDX(3, 1, 2)]);
    assert(q.flow[IDX(3, 0, 1)] == 0 && q.flow[IDX(3, 1, 2)] == 0);
    assert(nombre_aretes(&q, 1) == 3);
    for (int i = 0; i < 3; i++) {
        int somme = 0;
        for (int j = 0; j < 3; j++) somme += q.flow[IDX(3, i, j)];
        assert(somme == p.prov[i]);
    }
    for (int j = 0; j < 3; j++) {
        int somme = 0;
        for (int i = 0; i < 3; i++) somme += q.flow[IDX(3, i, j)];
        assert(somme == p.cmd[j]);
    }
    puts("OK : completion minimale, flux nuls et contraintes conservees");

    completer_connexite(&p, &q);
    assert(nombre_aretes(&q, 0) == 5);
    puts("OK : graphe deja connexe inchange");

    q.base[IDX(3, 0, 0)] = 0;
    q.base[IDX(3, 0, 1)] = 0;
    assert(composantes(&q, comp, file) == 3);
    puts("OK : sommets isoles detectes");
    return 0;
}
