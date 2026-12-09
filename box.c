#include <stdio.h>
#include "box.h"

void initialiser_box(Box boxes[], int nb_box) {
    if (boxes == NULL || nb_box <= 0) {
        return;
    }

    for (int i = 0; i < nb_box; i++) {
        boxes[i].num_box = i + 1;
        boxes[i].occupe = 0;
        boxes[i].dossier = NULL;
    }
}

int affecter_box(Box boxes[], int nb_box, Dossier *d) {
    if (boxes == NULL || nb_box <= 0 || d == NULL) {
        return -1;
    }

    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe == 0) {
            boxes[i].occupe = 1;
            boxes[i].dossier = d;
            d->num_box = boxes[i].num_box;
            maj_etat_dossier(d, 1);
            return boxes[i].num_box;
        }
    }

    return -1;
}

void liberer_box(Box boxes[], int nb_box, int num_box, NoeudABR **abr) {
    if (boxes == NULL || num_box < 1 || num_box > nb_box) {
        printf("Numero de box invalide.\n");
        return;
    }

    int idx = num_box - 1;
    if (boxes[idx].occupe == 0 || boxes[idx].dossier == NULL) {
        printf("Le box %d est deja libre.\n", num_box);
        return;
    }

    Dossier *d = boxes[idx].dossier;
    maj_etat_dossier(d, 2);
    d->num_box = -1;

    if (abr != NULL) {
        *abr = inserer_abr(*abr, d);
    }

    boxes[idx].occupe = 0;
    boxes[idx].dossier = NULL;
    printf("Box %d libere. Dossier #%d archive comme Traite.\n", num_box, d->id_dossier);
}

void afficher_box(const Box boxes[], int nb_box) {
    printf("\n--- ETAT DES BOX DE CONSULTATION ---\n");
    if (boxes == NULL || nb_box <= 0) {
        printf("Aucun box disponible.\n");
        printf("------------------------------------\n");
        return;
    }

    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL) {
            printf("Box %d : OCCUPE (Dossier #%d - Patient ID %d)\n",
                   boxes[i].num_box, boxes[i].dossier->id_dossier, boxes[i].dossier->id_patient);
        } else {
            printf("Box %d : LIBRE\n", boxes[i].num_box);
        }
    }
    printf("------------------------------------\n");
}
