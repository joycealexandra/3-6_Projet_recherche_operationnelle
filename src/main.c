//
// Created by HP on 08/12/2026.
//
#include "transport.h"
#include <stdio.h>

static void restaurer_console(void)
{
#ifdef _WIN32
    freopen("CON", "w", stdout);
#else
    freopen("/dev/tty", "w", stdout);
#endif
}

static void executer_et_sauvegarder(const Probleme *p, int num_prob, int algo)
{
    char fichier_trace[400];
    const char *suffixe = (algo == 1) ? "no" : "bh";
    const char *nom_algo = (algo == 1) ? "NORD-OUEST" : "BALAS-HAMMER";

    snprintf(fichier_trace, sizeof fichier_trace, "../traces/3-6-trace%d-%s.txt", num_prob, suffixe);

    /* 1. Affichage dans la console */
    VERBOSE = 1;
    printf("\n=== GROUPE NEW 3 - EQUIPE 6 | PROBLEME %d | %s ===\n", num_prob, nom_algo);
    resoudre_probleme(p, algo);

    /* 2. Enregistrement dans le fichier de trace */
    if (freopen(fichier_trace, "w", stdout) != NULL) {
        printf("=== GROUPE NEW 3 - EQUIPE 6 | PROBLEME %d | %s ===\n", num_prob, nom_algo);
        resoudre_probleme(p, algo);
        fflush(stdout);
        restaurer_console();
        printf("\nTrace enregistree avec succes dans : %s\n", fichier_trace);
    } else {
        fprintf(stderr, "\nErreur : impossible d'ouvrir %s (verifiez que le dossier traces existe).\n", fichier_trace);
    }
}

int main(void)
{
    int choix;
    int probleme;
    int algo;
    char fichier[200];
    Probleme p;

    do
    {
        printf("\n================ MENU PROJET TRANSPORT (3-6) ================\n");
        printf("1. Tester un probleme de transport (1 a 24)\n");
        printf("2. Generer automatiquement les 48 traces (NO + BH)\n");
        printf("0. Quitter\n");
        printf("Entrez votre choix : ");

        choix = -1;
        if (scanf("%d", &choix) != 1)
            choix = -1;
        while (getchar() != '\n');

        switch (choix)
        {
        case 1:
            printf("Entrez le numero du probleme a traiter (1 a 24) : ");
            if (scanf("%d", &probleme) != 1 || probleme < 1 || probleme > 24)
            {
                while (getchar() != '\n');
                printf("Ce probleme n'existe pas.\n");
                break;
            }
            while (getchar() != '\n');

            snprintf(fichier, sizeof fichier, "../Problèmes/probleme%d.txt", probleme);
            if (!lire_probleme(fichier, &p))
            {
                printf("Erreur lors de la lecture de %s.\n", fichier);
                break;
            }

            printf("Choisissez l'algorithme initial (1 = Nord-Ouest, 2 = Balas-Hammer) : ");
            if (scanf("%d", &algo) != 1 || (algo != 1 && algo != 2))
            {
                while (getchar() != '\n');
                printf("Algorithme invalide.\n");
                liberer_probleme(&p);
                break;
            }
            while (getchar() != '\n');

            executer_et_sauvegarder(&p, probleme, algo);
            liberer_probleme(&p);
            break;

        case 2:
            for (int num = 1; num <= 24; num++)
            {
                snprintf(fichier, sizeof fichier, "../Problèmes/probleme%d.txt", num);
                if (!lire_probleme(fichier, &p))
                {
                    printf("Erreur lecture %s\n", fichier);
                    continue;
                }
                executer_et_sauvegarder(&p, num, 1); /* Nord-Ouest */
                executer_et_sauvegarder(&p, num, 2); /* Balas-Hammer */
                liberer_probleme(&p);
            }
            printf("\nGeneration des 48 traces terminee !\n");
            break;

        case 0:
            printf("Fin du programme.\n");
            break;

        default:
            printf("Choix invalide.\n");
            break;
        }
    } while (choix != 0);

    return 0;
}