#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "patient.h"

Patient* creer_patient(int id, const char* nom, const char* prenom, int age) {
    Patient* p = (Patient*)malloc(sizeof(Patient));
    if (p == NULL) {
        printf("Erreur d'allocation memoire pour le patient.\n");
        return NULL;
    }
    p->id_patient = id;
    strncpy(p->nom, nom, sizeof(p->nom) - 1);
    p->nom[sizeof(p->nom) - 1] = '\0';
    strncpy(p->prenom, prenom, sizeof(p->prenom) - 1);
    p->prenom[sizeof(p->prenom) - 1] = '\0';
    p->age = age;
    p->suivant = NULL;
    return p;
}

Patient* rechercher_patient(ListePatients liste, int id) {
    Patient* courant = liste;
    while (courant != NULL) {
        if (courant->id_patient == id) return courant;
        courant = courant->suivant;
    }
    return NULL;
}

void ajouter_patient(ListePatients* liste, Patient* p) {
    if (liste == NULL || p == NULL) return;
    p->suivant = *liste;
    *liste = p;
}

void afficher_patient(const Patient* p) {
    if (p == NULL) {
        printf("Patient introuvable.\n");
        return;
    }
    printf("[Patient #%d] %s %s (%d ans)\n", p->id_patient, p->prenom, p->nom, p->age);
}

