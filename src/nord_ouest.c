#include "transport.h"

// Méthode du Nord-Ouest
void nord_ouest(const Probleme *p, Proposition *q)
{
    int prov[MAX], cmd[MAX];
    int i = 0, j = 0;

    // Initialisation de la proposition
    init_proposition(q, p->n, p->m);

    // Copie des provisions
    for (int k = 0; k < p->n; k++)
    {
        prov[k] = p->prov[k];
    }

    // Copie des commandes
    for (int k = 0; k < p->m; k++)
    {
        cmd[k] = p->cmd[k];
    }

    while (i < p->n && j < p->m)
    {
        // Quantité maximale à transporter
        int quantite;

        if (prov[i] < cmd[j])
            quantite = prov[i];
        else
            quantite = cmd[j];

        // Enregistrement du transport
        q->flow[i][j] = quantite;
        q->base[i][j] = (quantite > 0);

        // Mise à jour des quantités restantes
        prov[i] -= quantite;
        cmd[j] -= quantite;

        // Passage au fournisseur suivant
        if (prov[i] == 0)
            i++;

        // Passage au client suivant
        if (cmd[j] == 0)
            j++;
    }
}

// Calcul du coût total du transport
int cout_total(const Probleme *p, const Proposition *q)
{
    int total = 0;

    for (int i = 0; i < p->n; i++)
    {
        for (int j = 0; j < p->m; j++)
        {
            total += p->cost[i][j] * q->flow[i][j];
        }
    }

    return total;
}