#include <stdio.h>
#include "stats.h"

/* Nombre de dossiers en attente de priorite 'priorite_cible' (1, 2 ou 3).
   Toute autre valeur (ex. 0) compte tous les dossiers en attente. */
int compter_en_attente(FileAttente* file, int priorite_cible) {
    if (file == NULL) return 0;

    int total = 0;
    NoeudAttente* courant = file->tete;
    while (courant != NULL) {
        if (priorite_cible < 1 || priorite_cible > 3 ||
            courant->dossier->priorite == priorite_cible) {
            total++;
        }
        courant = courant->suivant;
    }
    return total;
}

static void compter_traites(const NoeudABR* racine, int par_priorite[4]) {
    if (racine == NULL) return;
    compter_traites(racine->gauche, par_priorite);

    int p = racine->dossier->priorite;
    if (p < 1 || p > 3) p = 3;
    par_priorite[p]++;

    compter_traites(racine->droite, par_priorite);
}

void calculer_bilan(FileAttente* file, NoeudABR* racine) {
    int attente_total = compter_en_attente(file, 0);
    int traites[4] = {0, 0, 0, 0};
    compter_traites(racine, traites);
    int traites_total = traites[1] + traites[2] + traites[3];

    printf("\n========= BILAN DU SERVICE =========\n");
    printf("Dossiers en attente : %d\n", attente_total);
    printf("   - Critique (P1) : %d\n", compter_en_attente(file, 1));
    printf("   - Urgent   (P2) : %d\n", compter_en_attente(file, 2));
    printf("   - Standard (P3) : %d\n", compter_en_attente(file, 3));
    printf("Dossiers traites    : %d\n", traites_total);
    printf("   - Critique (P1) : %d\n", traites[1]);
    printf("   - Urgent   (P2) : %d\n", traites[2]);
    printf("   - Standard (P3) : %d\n", traites[3]);
    printf("Total (attente + traites) : %d\n", attente_total + traites_total);
    printf("====================================\n");
}
