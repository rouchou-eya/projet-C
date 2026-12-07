#include <stdio.h>
#include <stdlib.h>
#include "file_attente.h"

static const char* libelle_priorite(int priorite) {
    switch (priorite) {
        case 1:  return "Critique (P1)";
        case 2:  return "Urgent (P2)";
        default: return "Standard (P3)";
    }
}

void initialiser_file(FileAttente* file) {
    if (file == NULL) return;
    file->tete = NULL;
    file->taille = 0;
}

void enfiler_priorite(FileAttente* file, Dossier* d) {
    if (file == NULL || d == NULL) return;

    NoeudAttente* nouveau = (NoeudAttente*)malloc(sizeof(NoeudAttente));
    if (nouveau == NULL) {
        printf("Erreur d'allocation memoire pour la file d'attente.\n");
        return;
    }
    nouveau->dossier = d;
    nouveau->suivant = NULL;

    // Insertion en tete si file vide ou priorite strictement plus haute (1 < 2 < 3)
    if (file->tete == NULL || d->priorite < file->tete->dossier->priorite) {
        nouveau->suivant = file->tete;
        file->tete = nouveau;
    } else {
        // FIFO a priorite egale : on avance tant que suivant->priorite <= d->priorite
        NoeudAttente* courant = file->tete;
        while (courant->suivant != NULL && courant->suivant->dossier->priorite <= d->priorite) {
            courant = courant->suivant;
        }
        nouveau->suivant = courant->suivant;
        courant->suivant = nouveau;
    }

    file->taille++;
}

Dossier* defiler_prochain(FileAttente* file) {
    if (file == NULL || file->tete == NULL) {
        return NULL;
    }

    NoeudAttente* a_retirer = file->tete;
    Dossier* d = a_retirer->dossier;

    file->tete = a_retirer->suivant;
    file->taille--;
    free(a_retirer);

    return d;
}

void afficher_attente(const FileAttente* file, ListePatients patients) {
    if (file == NULL || file->tete == NULL) {
        printf("La file d'attente est vide.\n");
        return;
    }

    printf("\n--- FILE D'ATTENTE (%d patient(s)) ---\n", file->taille);
    NoeudAttente* courant = file->tete;
    int rang = 1;

    while (courant != NULL) {
        Dossier* d = courant->dossier;
        Patient* p = rechercher_patient(patients, d->id_patient);

        if (p != NULL) {
            printf("%d. [Dossier #%d] %s %s (ID %d, %d ans) | %s | Motif: %s\n",
                   rang, d->id_dossier, p->prenom, p->nom, p->id_patient, p->age,
                   libelle_priorite(d->priorite), d->motif);
        } else {
            printf("%d. [Dossier #%d] Patient ID %d | %s | Motif: %s\n",
                   rang, d->id_dossier, d->id_patient,
                   libelle_priorite(d->priorite), d->motif);
        }

        courant = courant->suivant;
        rang++;
    }
    printf("--------------------------------------\n");
}

int reclasser_priorite(FileAttente* file, int id_dossier, int nouv_prio) {
    if (file == NULL || file->tete == NULL || nouv_prio < 1 || nouv_prio > 3) {
        return 0;
    }

    NoeudAttente* courant = file->tete;
    NoeudAttente* precedent = NULL;

    while (courant != NULL && courant->dossier->id_dossier != id_dossier) {
        precedent = courant;
        courant = courant->suivant;
    }

    if (courant == NULL) {
        return 0; // Dossier introuvable dans la file
    }

    Dossier* d = courant->dossier;
    if (d->priorite == nouv_prio) {
        return 1; // Deja a la bonne priorite
    }

    // Extraire le noeud de la file
    if (precedent == NULL) {
        file->tete = courant->suivant;
    } else {
        precedent->suivant = courant->suivant;
    }
    file->taille--;
    free(courant);

    // Mettre a jour la priorite et re-inserer au bon endroit
    d->priorite = nouv_prio;
    enfiler_priorite(file, d);
    return 1;
}
