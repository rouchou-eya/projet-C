#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "patient.h"
#include "dossier.h"
#include "file_attente.h"
#include "abr_dossiers.h"
#include "box.h"
#include "stats.h"
#include "persistance.h"

static void vider_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

static int dossier_existe_dans_file(const FileAttente* file, int id_dossier) {
    NoeudAttente* courant = file->tete;
    while (courant != NULL) {
        if (courant->dossier->id_dossier == id_dossier) return 1;
        courant = courant->suivant;
    }
    return 0;
}

static int dossier_existe_dans_box(const Box boxes[], int nb_box, int id_dossier) {
    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL && boxes[i].dossier->id_dossier == id_dossier) {
            return 1;
        }
    }
    return 0;
}

static void liberer_memoire(ListePatients* patients, FileAttente* file, NoeudABR** abr, Box boxes[], int nb_box) {
    Patient* p = *patients;
    while (p != NULL) {
        Patient* tmp = p;
        p = p->suivant;
        free(tmp);
    }
    *patients = NULL;

    while (file->tete != NULL) {
        Dossier* d = defiler_prochain(file);
        free(d);
    }

    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL) {
            free(boxes[i].dossier);
            boxes[i].dossier = NULL;
            boxes[i].occupe = 0;
        }
    }

    liberer_abr(*abr);
    *abr = NULL;
}

int main(void) {
    ListePatients patients = NULL;
    FileAttente file;
    NoeudABR* abr = NULL;
    Box boxes[NB_BOX_MAX];

    initialiser_file(&file);
    initialiser_box(boxes, NB_BOX_MAX);
    charger_donnees(&patients, &file, &abr);

    int choix = -1;
    while (choix != 0) {
        printf("\n========= GESTION DES URGENCES =========\n");
        printf("1. Enregistrer une arrivee (Patient + Dossier)\n");
        printf("2. Afficher la file d'attente\n");
        printf("3. Appeler le prochain patient (Affecter un box)\n");
        printf("4. Liberer un box (Terminer consultation)\n");
        printf("5. Afficher l'etat des box\n");
        printf("6. Reclasser la priorite d'un dossier en attente\n");
        printf("7. Consulter les dossiers deja traites\n");
        printf("8. Rechercher un dossier traite par ID\n");
        printf("9. Afficher les statistiques du service\n");
        printf("10. Sauvegarder les donnees\n");
        printf("0. Sauvegarder et quitter\n");
        printf("Votre choix : ");

        if (scanf("%d", &choix) != 1) {
            vider_buffer();
            printf("Saisie invalide. Entrez un nombre.\n");
            continue;
        }
        vider_buffer();

        if (choix == 1) {
            int id_dossier, id_patient, priorite;
            char motif[100];

            printf("ID du dossier : ");
            if (scanf("%d", &id_dossier) != 1) { vider_buffer(); continue; }
            vider_buffer();

            if (dossier_existe_dans_file(&file, id_dossier) || dossier_existe_dans_box(boxes, NB_BOX_MAX, id_dossier) || rechercher_abr(abr, id_dossier) != NULL) {
                printf("Erreur : Un dossier avec l'ID %d existe deja.\n", id_dossier);
                continue;
            }

            printf("ID du patient : ");
            if (scanf("%d", &id_patient) != 1) { vider_buffer(); continue; }
            vider_buffer();

            printf("Motif d'admission : ");
            fgets(motif, sizeof(motif), stdin);
            motif[strcspn(motif, "\n")] = '\0';

            printf("Priorite (1 = Critique, 2 = Urgent, 3 = Standard) : ");
            if (scanf("%d", &priorite) != 1) { vider_buffer(); continue; }
            vider_buffer();

            Dossier* d = creer_ou_charger_dossier(&patients, id_dossier, id_patient, motif, priorite);
            if (d != NULL) {
                enfiler_priorite(&file, d);
                printf("Dossier #%d ajoute en file d'attente.\n", d->id_dossier);
            }
        } else if (choix == 2) {
            afficher_attente(&file, patients);
        } else if (choix == 3) {
            if (file.tete == NULL) {
                printf("Aucun patient en attente.\n");
                continue;
            }
            int box_libre = -1;
            for (int i = 0; i < NB_BOX_MAX; i++) {
                if (boxes[i].occupe == 0) { box_libre = i; break; }
            }
            if (box_libre == -1) {
                printf("Tous les box sont occupes. Liberez un box avant d'appeler.\n");
                continue;
            }
            Dossier* prochain = defiler_prochain(&file);
            int num = affecter_box(boxes, NB_BOX_MAX, prochain);
            printf("Appel du Dossier #%d -> Oriente vers le Box %d.\n", prochain->id_dossier, num);
        } else if (choix == 4) {
            int num_box;
            afficher_box(boxes, NB_BOX_MAX);
            printf("Numero du box a liberer (1-%d) : ", NB_BOX_MAX);
            if (scanf("%d", &num_box) == 1) {
                liberer_box(boxes, NB_BOX_MAX, num_box, &abr);
            }
            vider_buffer();
        } else if (choix == 5) {
            afficher_box(boxes, NB_BOX_MAX);
        } else if (choix == 6) {
            int id_d, nouv_p;
            printf("ID du dossier en attente : ");
            if (scanf("%d", &id_d) != 1) { vider_buffer(); continue; }
            printf("Nouvelle priorite (1, 2 ou 3) : ");
            if (scanf("%d", &nouv_p) != 1) { vider_buffer(); continue; }
            vider_buffer();

            if (reclasser_priorite(&file, id_d, nouv_p)) {
                printf("Priorite du dossier #%d mise a jour.\n", id_d);
            } else {
                printf("Dossier introuvable en file d'attente ou priorite invalide.\n");
            }
        } else if (choix == 7) {
            printf("\n--- DOSSIERS DEJA TRAITES (ABR) ---\n");
            filtrer_traites(abr, &patients);
            printf("------------------------------------\n");
        } else if (choix == 8) {
            int id_d;
            printf("ID du dossier a rechercher : ");
            if (scanf("%d", &id_d) == 1) {
                Dossier* d = rechercher_abr(abr, id_d);
                if (d != NULL) {
                    printf("Trouve : Dossier #%d | Patient ID %d | Prio %d | Motif: %s\n",
                           d->id_dossier, d->id_patient, d->priorite, d->motif);
                } else {
                    printf("Dossier #%d non trouve dans les archives.\n", id_d);
                }
            }
            vider_buffer();
        } else if (choix == 9) {
            calculer_bilan(&file, abr);
        } else if (choix == 10) {
            sauvegarder_donnees(patients, &file, abr);
        } else if (choix == 0) {
            /* Les dossiers encore en consultation retournent en file pour ne pas etre perdus. */
            for (int i = 0; i < NB_BOX_MAX; i++) {
                if (boxes[i].occupe && boxes[i].dossier != NULL) {
                    Dossier* d = boxes[i].dossier;
                    printf("Box %d : dossier #%d remis en file d'attente avant la sauvegarde.\n", boxes[i].num_box, d->id_dossier);
                    d->num_box = -1;
                    maj_etat_dossier(d, 0);
                    enfiler_priorite(&file, d);
                    boxes[i].occupe = 0;
                    boxes[i].dossier = NULL;
                }
            }
            sauvegarder_donnees(patients, &file, abr);
            liberer_memoire(&patients, &file, &abr, boxes, NB_BOX_MAX);
            printf("Memoire liberee. Au revoir !\n");
        } else {
            printf("Choix inconnu.\n");
        }
    }

    return 0;
}
