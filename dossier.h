#ifndef DOSSIER_H
#define DOSSIER_H

#include "patient.h"

// Etat: 0 = En attente, 1 = En cours, 2 = Traite
typedef struct Dossier {
    int id_dossier;
    int id_patient;
    char motif[100];
    int priorite; // 1 = Critique, 2 = Urgent, 3 = Standard
    int etat;
    int num_box;
} Dossier;

Dossier* creer_ou_charger_dossier(ListePatients* liste_patients, int id_dossier, int id_patient, const char* motif, int priorite);
void lier_patient(Dossier* d, int id_patient);
void maj_etat_dossier(Dossier* d, int nouvel_etat);
int lire_etat(const Dossier* d);

#endif
















































































































