
#include "transport.h"


static int provision_restante[MAX];
static int commande_restante[MAX];
static char ligne_active[MAX];
static char colonne_active[MAX];
static int penalite_ligne[MAX];
static int penalite_colonne[MAX];
static int colonne_du_min_de_ligne[MAX];
static int ligne_du_min_de_colonne[MAX];
static int couts_restants[MAX][MAX];


static int penalite(const Probleme *p, int indice, int est_ligne, int *position_du_min)
{
    int plus_petit_cout = 2147483647;
    int deuxieme_plus_petit_cout = 2147483647;
    int nb_cases_actives = 0;
    int nb_cases_a_parcourir = est_ligne ? p->m : p->n;

    *position_du_min = -1;
    for (int position = 0; position < nb_cases_a_parcourir; position++) {

        if (est_ligne ? !colonne_active[position] : !ligne_active[position]) continue;

        int cout = est_ligne ? p->cost[indice][position] : p->cost[position][indice];
        nb_cases_actives++;
        if (cout < plus_petit_cout) {
            deuxieme_plus_petit_cout = plus_petit_cout;
            plus_petit_cout = cout;
            *position_du_min = position;
        } else if (cout < deuxieme_plus_petit_cout) {
            deuxieme_plus_petit_cout = cout;
        }
    }
    if (nb_cases_actives < 2) return 0;
    return deuxieme_plus_petit_cout - plus_petit_cout;
}

static void afficher_etape(const Probleme *p, int etape, int penalite_max)
{
    if (!VERBOSE) return;
    for (int i = 0; i < p->n; i++)
        for (int j = 0; j < p->m; j++)
            couts_restants[i][j] = (ligne_active[i] && colonne_active[j]) ? p->cost[i][j] : CASE_VIDE;

    char titre[96];
    snprintf(titre, sizeof titre, "Étape %d : coûts restants et pénalités", etape);
    print_table(titre, p->n, p->m, &couts_restants[0][0], MAX,
                penalite_ligne, "Pénalité", penalite_colonne, "Pénalité");

    printf("Pénalité maximale = %d :", penalite_max);
    for (int i = 0; i < p->n; i++)
        if (ligne_active[i] && penalite_ligne[i] == penalite_max) printf(" ligne P%d", i + 1);
    for (int j = 0; j < p->m; j++)
        if (colonne_active[j] && penalite_colonne[j] == penalite_max) printf(" colonne C%d", j + 1);
    printf("\n");
}

void balas_hammer(const Probleme *p, Proposition *q)
{
    int n = p->n, m = p->m;
    int nb_lignes_actives = 0, nb_colonnes_actives = 0;

    init_proposition(q, n, m);
    for (int i = 0; i < n; i++) {
        provision_restante[i] = p->prov[i];
        ligne_active[i] = provision_restante[i] > 0;
        nb_lignes_actives += ligne_active[i];
    }
    for (int j = 0; j < m; j++) {
        commande_restante[j] = p->cmd[j];
        colonne_active[j] = commande_restante[j] > 0;
        nb_colonnes_actives += colonne_active[j];
    }

    if (VERBOSE) printf("\n--- Algorithme de Balas-Hammer ---\n");
    int etape = 0;
    while (nb_lignes_actives > 0 && nb_colonnes_actives > 0) {
        etape++;


        int penalite_max = -1;
        for (int i = 0; i < n; i++) {
            penalite_ligne[i] = CASE_VIDE;
            if (!ligne_active[i]) continue;
            penalite_ligne[i] = penalite(p, i, 1, &colonne_du_min_de_ligne[i]);
            if (penalite_ligne[i] > penalite_max) penalite_max = penalite_ligne[i];
        }
        for (int j = 0; j < m; j++) {
            penalite_colonne[j] = CASE_VIDE;
            if (!colonne_active[j]) continue;
            penalite_colonne[j] = penalite(p, j, 0, &ligne_du_min_de_colonne[j]);
            if (penalite_colonne[j] > penalite_max) penalite_max = penalite_colonne[j];
        }

        afficher_etape(p, etape, penalite_max);


        int ligne_choisie = -1, colonne_choisie = -1;
        int cout_choisi = 2147483647, quantite_choisie = -1;

        for (int i = 0; i < n; i++) {
            if (!ligne_active[i] || penalite_ligne[i] != penalite_max) continue;
            int j = colonne_du_min_de_ligne[i];
            int quantite_possible = provision_restante[i] < commande_restante[j]
                                  ? provision_restante[i] : commande_restante[j];
            if (p->cost[i][j] < cout_choisi ||
                (p->cost[i][j] == cout_choisi && quantite_possible > quantite_choisie)) {
                ligne_choisie = i;
                colonne_choisie = j;
                cout_choisi = p->cost[i][j];
                quantite_choisie = quantite_possible;
            }
        }
        for (int j = 0; j < m; j++) {
            if (!colonne_active[j] || penalite_colonne[j] != penalite_max) continue;
            int i = ligne_du_min_de_colonne[j];
            int quantite_possible = provision_restante[i] < commande_restante[j]
                                  ? provision_restante[i] : commande_restante[j];
            if (p->cost[i][j] < cout_choisi ||
                (p->cost[i][j] == cout_choisi && quantite_possible > quantite_choisie)) {
                ligne_choisie = i;
                colonne_choisie = j;
                cout_choisi = p->cost[i][j];
                quantite_choisie = quantite_possible;
            }
        }

        int quantite = quantite_choisie;
        q->flow[ligne_choisie][colonne_choisie] = quantite;
        q->base[ligne_choisie][colonne_choisie] = 1;
        provision_restante[ligne_choisie] -= quantite;
        commande_restante[colonne_choisie] -= quantite;
        if (VERBOSE)
            printf("Arête choisie : (P%d,C%d), coût %d, quantité %d\n",
                   ligne_choisie + 1, colonne_choisie + 1, cout_choisi, quantite);

        if (provision_restante[ligne_choisie] == 0) {
            ligne_active[ligne_choisie] = 0;
            nb_lignes_actives--;
            if (VERBOSE) printf("  -> ligne P%d saturée\n", ligne_choisie + 1);
        }
        if (commande_restante[colonne_choisie] == 0) {
            colonne_active[colonne_choisie] = 0;
            nb_colonnes_actives--;
            if (VERBOSE) printf("  -> colonne C%d saturée\n", colonne_choisie + 1);
        }
    }
}
