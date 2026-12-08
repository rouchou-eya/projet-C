#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dossier.h"

void lier_patient(Dossier* d, int id_patient) {
    if (d != NULL) {
        d->id_patient = id_patient;
    }
}

Dossier* creer_ou_charger_dossier(ListePatients* liste_patients, int id_dossier, int id_patient, const char* motif, int priorite) {
    if (liste_patients == NULL) return NULL;

    Patient* p = rechercher_patient(*liste_patients, id_patient);

    if (p == NULL) {
        char nom[50];
        char prenom[50];
        int age = 0;

        printf("Nouveau patient (ID %d). Entrez le nom : ", id_patient);
        scanf("%49s", nom);

        printf("Entrez le prenom : ");
        scanf("%49s", prenom);

        printf("Entrez l'age : ");
        scanf("%d", &age);

        p = creer_patient(id_patient, nom, prenom, age);
        if (p == NULL) return NULL;

        ajouter_patient(liste_patients, p);
    }

    Dossier* d = (Dossier*)malloc(sizeof(Dossier));
    if (d == NULL) {
        printf("Erreur d'allocation memoire pour le dossier.\n");
        return NULL;
    }

    d->id_dossier = id_dossier;
    lier_patient(d, id_patient);

    strncpy(d->motif, motif, sizeof(d->motif) - 1);
    d->motif[sizeof(d->motif) - 1] = '\0';

    d->priorite = (priorite >= 1 && priorite <= 3) ? priorite : 3;
    d->etat = 0;      // En attente
    d->num_box = -1;  // Aucun box assigne

    return d;
}

void maj_etat_dossier(Dossier* d, int nouvel_etat) {
    if (d != NULL && nouvel_etat >= 0 && nouvel_etat <= 2) {
        d->etat = nouvel_etat;
    }
}

int lire_etat(const Dossier* d) {
    if (d == NULL) return -1;
    return d->etat;
}
