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

#endif
