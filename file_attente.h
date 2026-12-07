#include "file_attente.h"

static Patient* trouver_patient_par_id(ListePatients* patients, int id_patient) {
    if (patients == NULL) {
        return NULL;
    }
    Patient* courant = patients->tete;
    while (courant != NULL) {
        if (courant->id_patient == id_patient) {
            return courant;
        }
        courant = courant->suivant;
    }
    return NULL;
}

static const char* libelle_priorite(int priorite) {
    switch (priorite) {
        case 1:  return "Urgence absolue (P1)";
        case 2:  return "Urgence relative (P2)";
        case 3:  return "Consultation simple (P3)";
        default: return "Priorite inconnue";
    }
}

void enfiler_priorite(FileAttente* file, Dossier* d) {
    if (file == NULL || d == NULL) {
        return;
    }

    ElementQueue* nouveau = (ElementQueue*)malloc(sizeof(ElementQueue));
    if (nouveau == NULL) {
        perror("Erreur d'allocation memoire pour ElementQueue");
        return;
    }
    nouveau->dossier = d;
    nouveau->suivant = NULL;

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

    while (courant != NULL) {
        Dossier* d = courant->dossier;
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