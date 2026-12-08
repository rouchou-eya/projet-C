#ifndef FILE_ATTENTE_H
#define FILE_ATTENTE_H

#include "dossier.h"
#include "patient.h"

typedef struct NoeudAttente {
    Dossier* dossier;
    struct NoeudAttente* suivant;
} NoeudAttente;

typedef struct FileAttente {
    NoeudAttente* tete;
    int taille;
} FileAttente;

void initialiser_file(FileAttente* file);
void enfiler_priorite(FileAttente* file, Dossier* d);
Dossier* defiler_prochain(FileAttente* file);
void afficher_attente(const FileAttente* file, ListePatients patients);
int reclasser_priorite(FileAttente* file, int id_dossier, int nouv_prio);

<<<<<<< HEAD
    /* Insertion en tete si la file est vide ou si la nouvelle priorite est strictement plus urgente (valeur plus petite) */
    if (file->tete == NULL || d->priorite < file->tete->dossier->priorite) {
        nouveau->suivant = file->tete;
        file->tete = nouveau;
        return;
    }

    /* Avancer tant que le suivant a une priorite plus urgente ou egale (FIFO a priorite egale) */
    ElementQueue* courant = file->tete;
    while (courant->suivant != NULL && courant->suivant->dossier->priorite <= d->priorite) {
        courant = courant->suivant;
    }

    nouveau->suivant = courant->suivant;
    courant->suivant = nouveau;
}

void afficher_attente(FileAttente* file, ListePatients* patients) {
    if (file == NULL || file->tete == NULL) {
        printf("\n--- File d'attente ---\nAucun patient en attente.\n");
        return;
    }

    printf("\n--- File d'attente (par ordre de priorite) ---\n");
    ElementQueue* courant = file->tete;
    int position = 1;

    while (courant != NULL) 
        if (d != NULL) {
            Patient* p = trouver_patient_par_id(patients, d->id_patient);
            if (p != NULL) {
                printf("%d. [Dossier #%d | %s] %s %s (ID Patient: %d) - Motif: %s\n",
                       position,
                       d->id_dossier,
                       libelle_priorite(d->priorite),
                       p->nom,
                       p->prenom,
                       p->id_patient,
                       d->motif);
            } else {
                printf("%d. [Dossier #%d | %s] Patient ID %d - Motif: %s\n",
                       position,
                       d->id_dossier,
                       libelle_priorite(d->priorite),
                       d->id_patient,
                       d->motif);
            }
            position++;
        }
        courant = courant->suivant;
    }
}

Dossier* defiler_prochain(FileAttente* file) {
    if (file == NULL || file->tete == NULL) {
        return NULL;
    }

    ElementQueue* premier = file->tete;
    Dossier* d = premier->dossier;

    file->tete = premier->suivant;
    free(premier);

    return d;
}

#endif