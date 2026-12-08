#include "box.h"

GestionBoxes* creer_gestion_boxes(int nb_boxes) {
    if (nb_boxes <= 0) {
        nb_boxes = NB_BOX_DEFAULT;
    }

    GestionBoxes* gb = (GestionBoxes*)malloc(sizeof(GestionBoxes));
    if (gb == NULL) {
        perror("Erreur d'allocation memoire pour GestionBoxes");
        return NULL;
    }

    gb->boxes = (BoxConsultation*)calloc((size_t)nb_boxes, sizeof(BoxConsultation));
    if (gb->boxes == NULL) {
        perror("Erreur d'allocation memoire pour le tableau de boxes");
        free(gb);
        return NULL;
    }

    gb->nb_boxes = nb_boxes;
    for (int i = 0; i < nb_boxes; i++) {
        gb->boxes[i].numero_box = i + 1;
        gb->boxes[i].occupe = false;
        gb->boxes[i].dossier_courant = NULL;
    }

    return gb;
}

void liberer_gestion_boxes(GestionBoxes* gb) {
    if (gb == NULL) {
        return;
    }
    free(gb->boxes);
    free(gb);
}

int trouver_box_libre(const GestionBoxes* gb) {
    if (gb == NULL || gb->boxes == NULL) {
        return -1;
    }
    for (int i = 0; i < gb->nb_boxes; i++) {
        if (!gb->boxes[i].occupe) {
            return gb->boxes[i].numero_box;
        }
    }
    return -1;
}

bool affecter_box(GestionBoxes* gb, int numero_box, Dossier* d) {
    if (gb == NULL || gb->boxes == NULL || d == NULL) {
        return false;
    }
    if (numero_box < 1 || numero_box > gb->nb_boxes) {
        return false;
    }

    BoxConsultation* b = &gb->boxes[numero_box - 1];
    if (b->occupe || b->dossier_courant != NULL) {
        return false;
    }

    b->occupe = true;
    b->dossier_courant = d;
    snprintf(d->etat, sizeof(d->etat), "%s", "En cours");
    return true;
}

Dossier* liberer_box(GestionBoxes* gb, int numero_box) {
    if (gb == NULL || gb->boxes == NULL) {
        return NULL;
    }
    if (numero_box < 1 || numero_box > gb->nb_boxes) {
        return NULL;
    }

    BoxConsultation* b = &gb->boxes[numero_box - 1];
    if (!b->occupe) {
        return NULL;
    }

    Dossier* d = b->dossier_courant;
    if (d != NULL) {
        snprintf(d->etat, sizeof(d->etat), "%s", "Traité");
    }

    b->dossier_courant = NULL;
    b->occupe = false;
    return d;
}

void afficher_boxes(const GestionBoxes* gb) {
    if (gb == NULL || gb->boxes == NULL) {
        printf("\n--- Etat des boxes ---\nAucun box configure.\n");
        return;
    }

    printf("\n--- Etat des boxes (%d) ---\n", gb->nb_boxes);
    for (int i = 0; i < gb->nb_boxes; i++) {
        const BoxConsultation* b = &gb->boxes[i];
        if (b->occupe && b->dossier_courant != NULL) {
            printf("Box #%d : OCCUPE - Dossier #%d (Patient ID %d, P%d, Motif: %s)\n",
                   b->numero_box,
                   b->dossier_courant->id_dossier,
                   b->dossier_courant->id_patient,
                   b->dossier_courant->priorite,
                   b->dossier_courant->motif);
        } else if (b->occupe) {
            printf("Box #%d : OCCUPE (dossier non renseigne)\n", b->numero_box);
        } else {
            printf("Box #%d : LIBRE\n", b->numero_box);
        }
    }
}
