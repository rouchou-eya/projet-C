#include <stdio.h>
#include <stdlib.h>
#include "abr_dossiers.h"

static const char* libelle_priorite_abr(int priorite) {
    switch (priorite) {
        case 1:  return "Critique (P1)";
        case 2:  return "Urgent (P2)";
        default: return "Standard (P3)";
    }
}

/* Insertion dans l'ABR, cle = id_dossier. Un doublon d'ID est ignore. */
NoeudABR* inserer_abr(NoeudABR* racine, Dossier* d) {
    if (d == NULL) return racine;

    if (racine == NULL) {
        NoeudABR* n = (NoeudABR*)malloc(sizeof(NoeudABR));
        if (n == NULL) {
            printf("Erreur d'allocation memoire pour l'ABR.\n");
            return NULL;
        }
        n->dossier = d;
        n->gauche = NULL;
        n->droite = NULL;
        return n;
    }

    if (d->id_dossier < racine->dossier->id_dossier) {
        racine->gauche = inserer_abr(racine->gauche, d);
    } else if (d->id_dossier > racine->dossier->id_dossier) {
        racine->droite = inserer_abr(racine->droite, d);
    }
    return racine;
}

Dossier* rechercher_abr(NoeudABR* racine, int id_dossier) {
    while (racine != NULL) {
        int id = racine->dossier->id_dossier;
        if (id_dossier == id) return racine->dossier;
        racine = (id_dossier < id) ? racine->gauche : racine->droite;
    }
    return NULL;
}

/* Parcours infixe : les dossiers traites sortent tries par ID croissant. */
static void afficher_traites(const NoeudABR* racine, ListePatients patients, int* compteur) {
    if (racine == NULL) return;

    afficher_traites(racine->gauche, patients, compteur);

    const Dossier* d = racine->dossier;
    if (d != NULL && d->etat == 2) {
        Patient* p = rechercher_patient(patients, d->id_patient);
        if (p != NULL) {
            printf("Dossier #%d | %s %s (ID %d) | %s | Motif: %s\n",
                   d->id_dossier, p->prenom, p->nom, p->id_patient,
                   libelle_priorite_abr(d->priorite), d->motif);
        } else {
            printf("Dossier #%d | Patient ID %d | %s | Motif: %s\n",
                   d->id_dossier, d->id_patient,
                   libelle_priorite_abr(d->priorite), d->motif);
        }
        (*compteur)++;
    }

    afficher_traites(racine->droite, patients, compteur);
}

void filtrer_traites(NoeudABR* racine, ListePatients* patients) {
    ListePatients liste = (patients != NULL) ? *patients : NULL;
    int compteur = 0;

    afficher_traites(racine, liste, &compteur);
    if (compteur == 0) {
        printf("Aucun dossier traite pour le moment.\n");
    }
}

/* Libere les noeuds ET les dossiers qu'ils contiennent. */
void liberer_abr(NoeudABR* racine) {
    if (racine == NULL) return;
    liberer_abr(racine->gauche);
    liberer_abr(racine->droite);
    free(racine->dossier);
    free(racine);
}
