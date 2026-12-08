#ifndef PERSISTANCE_H
#define PERSISTANCE_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "box.h"

typedef struct NoeudDossier {
    Dossier data;
    struct NoeudDossier* suivant;
} NoeudDossier;

typedef struct {
    NoeudDossier* tete;
} ListeDossiers;

void initialiser_liste_dossiers(ListeDossiers* liste);
bool ajouter_dossier_liste(ListeDossiers* liste, Dossier d);
void liberer_liste_dossiers(ListeDossiers* liste);

bool sauvegarder_dossiers_csv(const char* chemin_fichier, const ListeDossiers* liste);
int charger_dossiers_csv(const char* chemin_fichier, ListeDossiers* liste);

#endif
