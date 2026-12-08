#ifndef BOX_H
#define BOX_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NB_BOX_DEFAULT 4
#define TAILLE_ETAT 32

typedef struct {
    int id_dossier;
    int id_patient;
    int priorite;
    char motif[100];
    char etat[TAILLE_ETAT];
} Dossier;

typedef struct {
    int numero_box;
    bool occupe;
    Dossier* dossier_courant;
} BoxConsultation;

typedef struct {
    BoxConsultation* boxes;
    int nb_boxes;
} GestionBoxes;

GestionBoxes* creer_gestion_boxes(int nb_boxes);
void liberer_gestion_boxes(GestionBoxes* gb);
int trouver_box_libre(const GestionBoxes* gb);
bool affecter_box(GestionBoxes* gb, int numero_box, Dossier* d);
Dossier* liberer_box(GestionBoxes* gb, int numero_box);
void afficher_boxes(const GestionBoxes* gb);

#endif
