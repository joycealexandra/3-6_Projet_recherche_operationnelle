#include <stdio.h>
#include "../src/transport.h"

// Detection d'un cycle par BFS
int detecter_cycle(const Proposition *q, int *cyc)
{
    int n = q->n;
    int m = q->m;
    int N = n + m;

    int visite[N];
    int parent[N];
    int file[N];
    int T1[N], T2[N];

    int debut, fin, u, v, voisin;
    int a, b, k;

    // Initialisation
    for (int i = 0; i < N; i++)
    {
        visite[i] = 0;
        parent[i] = -1;
    }

    // Parcours des sommets
    for (int s = 0; s < N; s++)
    {
        if (visite[s] == 1)
            continue;

        debut = 0;
        fin = 0;

        file[fin++] = s;
        visite[s] = 1;

        // Parcours en largeur
        while (debut < fin)
        {
            u = file[debut++];

            // Recherche des voisins
            for (v = 0; v < N; v++)
            {
                voisin = 0;

                if (u < n && v >= n)
                    voisin = q->base[IDX(m, u, v-n)];

                if (u >= n && v < n)
                    voisin = q->base[IDX(m, v, u-n)];

                if (voisin == 0)
                    continue;

                // Nouveau sommet
                if (visite[v] == 0)
                {
                    visite[v] = 1;
                    parent[v] = u;
                    file[fin++] = v;
                }

                // Cycle trouve
                else if (parent[u] != v)
                {
                    a = 0;
                    b = 0;
                    k = 0;

                    // Chemins vers la racine
                    for (int i = u; i != -1; i = parent[i])
                        T1[a++] = i;

                    for (int i = v; i != -1; i = parent[i])
                        T2[b++] = i;

                    // Ancetre commun
                    while (a > 0 && b > 0 &&
                           T1[a-1] == T2[b-1])
                    {
                        a--;
                        b--;
                    }

                    // Construction du cycle
                    for (int i = 0; i <= a; i++)
                        cyc[k++] = T1[i];

                    for (int i = b-1; i >= 0; i--)
                        cyc[k++] = T2[i];

                    return k;
                }
            }
        }
    }

    return 0; // Aucun cycle
}


// Maximisation sur le cycle
void maximiser_cycle(Proposition *q, int *cyc, int taille)
{
    int n = q->n;
    int m = q->m;

    int u, v, i, j;
    int delta = -1;
    int L = -1, C = -1;

    // Recherche du minimum
    for (int k = 1; k < taille; k += 2)
    {
        u = cyc[k];
        v = cyc[(k+1) % taille];

        i = (u < n) ? u : v;
        j = (u < n) ? v-n : u-n;

        if (delta == -1 || q->flow[IDX(m,i,j)] < delta)
        {
            delta = q->flow[IDX(m,i,j)];
            L = i;
            C = j;
        }
    }

    // Amelioration 2 : delta nul
    if (delta == 0)
    {
        q->base[IDX(m,L,C)] = 0;
        return;
    }

    // Modification des quantites
    for (int k = 0; k < taille; k++)
    {
        u = cyc[k];
        v = cyc[(k+1) % taille];

        i = (u < n) ? u : v;
        j = (u < n) ? v-n : u-n;

        if (k % 2 == 0)
            q->flow[IDX(m,i,j)] += delta;
        else
            q->flow[IDX(m,i,j)] -= delta;
    }

    // Suppression de l'arete nulle
    q->base[IDX(m,L,C)] = 0;
}


// Amelioration 1 : cycles repetes
void supprimer_cycles(Proposition *q)
{
    int cyc[q->n + q->m];
    int taille;

    taille = detecter_cycle(q, cyc);

    // Tant qu'un cycle existe
    while (taille > 0)
    {
        maximiser_cycle(q, cyc, taille);

        taille = detecter_cycle(q, cyc);
    }
}