#ifndef BOX_H
#define BOX_H

#include "dossier.h"
#include "abr_dossiers.h"

#define NB_BOX_MAX 3

typedef struct {
    int num_box;
    int occupe;
    Dossier *dossier;
} Box;

void initialiser_box(Box boxes[], int nb_box);
int affecter_box(Box boxes[], int nb_box, Dossier *d);
void liberer_box(Box boxes[], int nb_box, int num_box, NoeudABR **abr);
void afficher_box(const Box boxes[], int nb_box);

#endif
