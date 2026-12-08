#ifndef ABR_DOSSIERS_H
#define ABR_DOSSIERS_H

#include "patient.h"
#include "dossier.h"

typedef struct NoeudABR {
    Dossier* dossier;
    struct NoeudABR* gauche;
    struct NoeudABR* droite;
} NoeudABR;

// Slice 2: Core BST operations
NoeudABR* inserer_abr(NoeudABR* racine, Dossier* d);
Dossier* rechercher_abr(NoeudABR* racine, int id_dossier);
void filtrer_traites(NoeudABR* racine, ListePatients* patients);

// Memory cleanup helper (for liberer_memoire in main.c)
void liberer_abr(NoeudABR* racine);

#endif
