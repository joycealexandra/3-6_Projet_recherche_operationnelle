#include <stdio.h>

#define MAX 100

// 1. Detection d'un cycle par BFS
int detecter_cycle(int n, int m, int base[MAX][MAX],
                   int cycle[2 * MAX])
{
    int visite[2 * MAX] = {0};
    int parent[2 * MAX];
    int file[2 * MAX];
    int debut, fin, u, v, voisin;
    int a, b, k;

    // Parcours des sommets
    for (int s = 0; s < n + m; s++)
    {
        if (visite[s])
            continue;

        debut = 0;
        fin = 0;

        file[fin++] = s;
        visite[s] = 1;
        parent[s] = -1;

        while (debut < fin)
        {
            u = file[debut++];

            // Recherche des voisins
            for (v = 0; v < n + m; v++)
            {
                voisin = 0;

                if (u < n && v >= n)
                    voisin = base[u][v - n];

                if (u >= n && v < n)
                    voisin = base[v][u - n];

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
                    int T1[2 * MAX], T2[2 * MAX];
                    a = 0;
                    b = 0;
                    k = 0;

                    // Remonter vers la racine
                    for (int i = u; i != -1; i = parent[i])
                        T1[a++] = i;

                    for (int i = v; i != -1; i = parent[i])
                        T2[b++] = i;

                    // Trouver l'ancetre commun
                    while (a > 0 && b > 0 &&
                           T1[a-1] == T2[b-1])
                    {
                        a--;
                        b--;
                    }

                    // Construire le cycle
                    for (int i = 0; i <= a; i++)
                        cycle[k++] = T1[i];

                    for (int i = b-1; i >= 0; i--)
                        cycle[k++] = T2[i];

                    return k;
                }
            }
        }
    }

    return 0; // Aucun cycle
}


//  Maximisation sur le cycle
void maximiser_cycle(int n, int taille,
                     int X[MAX][MAX],
                     int base[MAX][MAX],
                     int cycle[2 * MAX])
{
    int i, j, u, v;
    int delta = -1;
    int L = -1, C = -1;

    // Recherche du minimum
    for (int k = 1; k < taille; k += 2)
    {
        u = cycle[k];
        v = cycle[(k+1) % taille];

        i = (u < n) ? u : v;
        j = (u < n) ? v-n : u-n;

        if (delta == -1 || X[i][j] < delta)
        {
            delta = X[i][j];
            L = i;
            C = j;
        }
    }

    printf("Delta = %d\n", delta);

    // Quand delta est nul
    if (delta == 0)
    {
        base[L][C] = 0;
        return;
    }

    // Ajouter ou retirer delta
    for (int k = 0; k < taille; k++)
    {
        u = cycle[k];
        v = cycle[(k+1) % taille];

        i = (u < n) ? u : v;
        j = (u < n) ? v-n : u-n;

        if (k % 2 == 0)
            X[i][j] += delta;
        else
            X[i][j] -= delta;
    }

    // Supprimer l'arete nulle
    base[L][C] = 0;
}


// cycles repetes
void supprimer_cycles(int n, int m,
                      int X[MAX][MAX],
                      int base[MAX][MAX]) {
    int cycle[2 * MAX];
    int taille;

    // Tant qu'un cycle existe
    while ((taille = detecter_cycle(n, m, base, cycle)) > 0)
    {
        printf("Cycle detecte\n");

        maximiser_cycle(n, taille, X, base, cycle);
    }

    printf("Aucun cycle restant\n");
}

int main()
{
    int n = 2, m = 2;

    // Matrice des quantites
    int X[MAX][MAX] = {
        {10, 20},
        {5, 15}
    };

    // Matrice des aretes
    int base[MAX][MAX] = {
        {1, 1},
        {1, 1}
    };

    supprimer_cycles(n, m, X, base);

    // Affichage du resultat
    printf("\nMatrice finale :\n");

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < m; j++)
            printf("%d\t", X[i][j]);

        printf("\n");
    }

    return 0;
}
