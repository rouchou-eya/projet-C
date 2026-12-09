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

/* Sauvegarde complete : les dossiers en consultation (box) sont ecrits en tete de la file,
   ils reviennent donc en attente au prochain chargement. */
static void sauvegarder_tout(ListePatients patients, FileAttente* file, NoeudABR* abr, Box boxes[], int nb_box) {
    NoeudAttente noeuds[NB_BOX_MAX];
    NoeudAttente* suivant = file->tete;
    int n = 0;

    for (int i = nb_box - 1; i >= 0 && n < NB_BOX_MAX; i--) {
        if (boxes[i].occupe && boxes[i].dossier != NULL) {
            noeuds[n].dossier = boxes[i].dossier;
            noeuds[n].suivant = suivant;
            suivant = &noeuds[n];
            n++;
        }
    }

    FileAttente temporaire;
    temporaire.tete = suivant;
    temporaire.taille = file->taille + n;
    sauvegarder_donnees(patients, &temporaire, abr);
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

/* ------------------------- Saisies securisees ------------------------- */

/* Lit une ligne complete (espaces autorises) ; vide le reste de la ligne si elle est trop longue.
   Retourne 0 en cas de fin de saisie (EOF). */
static int lire_ligne(char* dest, size_t taille) {
    if (fgets(dest, (int)taille, stdin) == NULL) {
        dest[0] = '\0';
        return 0;
    }
    if (strchr(dest, '\n') == NULL) {
        vider_buffer();
    }
    dest[strcspn(dest, "\r\n")] = '\0';
    return 1;
}

/* Redemande tant que la saisie n'est pas un entier entre min et max. Retourne 0 en cas d'EOF. */
static int lire_entier_borne(const char* invite, int min, int max, int* valeur) {
    char tampon[64];
    for (;;) {
        printf("%s", invite);
        if (!lire_ligne(tampon, sizeof(tampon))) return 0;

        int v;
        char reste;
        if (sscanf(tampon, "%d %c", &v, &reste) == 1 && v >= min && v <= max) {
            *valeur = v;
            return 1;
        }
        printf("Saisie invalide (entier entre %d et %d attendu).\n", min, max);
    }
}

/* ------------------------- Outils de recherche ------------------------- */

static const char* libelle_priorite_main(int priorite) {
    switch (priorite) {
        case 1:  return "Critique (P1)";
        case 2:  return "Urgent (P2)";
        default: return "Standard (P3)";
    }
}

static const char* libelle_etat(int etat) {
    switch (etat) {
        case 0:  return "En attente";
        case 1:  return "En cours (en consultation)";
        case 2:  return "Traite";
        default: return "Inconnu";
    }
}

/* Un patient ne peut pas avoir deux dossiers actifs (en attente ou en consultation). */
static int patient_a_dossier_actif(const FileAttente* file, const Box boxes[], int nb_box, int id_patient) {
    for (NoeudAttente* c = file->tete; c != NULL; c = c->suivant) {
        if (c->dossier->id_patient == id_patient) return 1;
    }
    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL && boxes[i].dossier->id_patient == id_patient) return 1;
    }
    return 0;
}

static Dossier* trouver_dossier(const FileAttente* file, const Box boxes[], int nb_box, NoeudABR* abr, int id_dossier) {
    for (NoeudAttente* c = file->tete; c != NULL; c = c->suivant) {
        if (c->dossier->id_dossier == id_dossier) return c->dossier;
    }
    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL && boxes[i].dossier->id_dossier == id_dossier) {
            return boxes[i].dossier;
        }
    }
    return rechercher_abr(abr, id_dossier);
}

/* ------------------------- Actions du menu ------------------------- */

static void enregistrer_arrivee(ListePatients* patients, FileAttente* file, NoeudABR** abr, Box boxes[], int nb_box) {
    int id_dossier, id_patient, priorite;
    char motif[100];

    if (!lire_entier_borne("ID du dossier : ", 1, 999999, &id_dossier)) return;
    if (trouver_dossier(file, boxes, nb_box, *abr, id_dossier) != NULL) {
        printf("Erreur : Un dossier avec l'ID %d existe deja.\n", id_dossier);
        return;
    }

    if (!lire_entier_borne("ID du patient : ", 1, 999999, &id_patient)) return;
    if (patient_a_dossier_actif(file, boxes, nb_box, id_patient)) {
        printf("Erreur : le patient %d a deja un dossier en attente ou en consultation.\n", id_patient);
        return;
    }

    do {
        printf("Motif d'admission : ");
        if (!lire_ligne(motif, sizeof(motif))) return;
        if (motif[0] == '\0') printf("Le motif ne peut pas etre vide.\n");
    } while (motif[0] == '\0');

    if (!lire_entier_borne("Priorite (1 = Critique, 2 = Urgent, 3 = Standard) : ", 1, 3, &priorite)) return;

    Dossier* d = creer_ou_charger_dossier(patients, id_dossier, id_patient, motif, priorite);
    if (d != NULL) {
        enfiler_priorite(file, d);
        printf("Dossier #%d ajoute en file d'attente.\n", d->id_dossier);
        sauvegarder_tout(*patients, file, *abr, boxes, nb_box);
    }
}

static void suivre_dossier(const FileAttente* file, const Box boxes[], int nb_box, NoeudABR* abr, ListePatients patients) {
    int id;
    if (!lire_entier_borne("ID du dossier a suivre : ", 1, 999999, &id)) return;

    Dossier* d = trouver_dossier(file, boxes, nb_box, abr, id);
    if (d == NULL) {
        printf("Dossier #%d introuvable.\n", id);
        return;
    }

    Patient* p = rechercher_patient(patients, d->id_patient);
    printf("\n--- SUIVI DU DOSSIER #%d ---\n", d->id_dossier);
    if (p != NULL) {
        printf("Patient  : %s %s (ID %d, %d ans)\n", p->prenom, p->nom, p->id_patient, p->age);
    } else {
        printf("Patient  : ID %d\n", d->id_patient);
    }
    printf("Motif    : %s\n", d->motif);
    printf("Priorite : %s\n", libelle_priorite_main(d->priorite));
    printf("Etat     : %s\n", libelle_etat(lire_etat(d)));

    if (d->etat == 1 && d->num_box > 0) {
        printf("Box      : %d\n", d->num_box);
    } else if (d->etat == 0) {
        int rang = 1;
        for (NoeudAttente* c = file->tete; c != NULL && c->dossier != d; c = c->suivant) rang++;
        printf("Position : %d sur %d dans la file d'attente\n", rang, file->taille);
    }
    printf("----------------------------\n");
}

static void afficher_patients(ListePatients patients) {
    int id;
    if (!lire_entier_borne("ID du patient (0 = afficher tous) : ", 0, 999999, &id)) return;

    if (id != 0) {
        afficher_patient(rechercher_patient(patients, id));
        return;
    }

    printf("\n--- PATIENTS ENREGISTRES ---\n");
    int total = 0;
    for (const Patient* p = patients; p != NULL; p = p->suivant) {
        afficher_patient(p);
        total++;
    }
    if (total == 0) {
        printf("Aucun patient enregistre.\n");
    } else {
        printf("Total : %d patient(s).\n", total);
    }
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
        printf("11. Suivre l'etat d'un dossier (par ID)\n");
        printf("12. Afficher / rechercher les patients\n");
        printf("0. Sauvegarder et quitter\n");
        printf("Votre choix : ");

        int lu = scanf("%d", &choix);
        if (lu == EOF) {
            choix = 0; /* fin de saisie (Ctrl+Z / Ctrl+D) : on quitte proprement */
        } else if (lu != 1) {
            vider_buffer();
            printf("Saisie invalide. Entrez un nombre.\n");
            continue;
        } else {
            vider_buffer();
        }

        if (choix == 1) {
            enregistrer_arrivee(&patients, &file, &abr, boxes, NB_BOX_MAX);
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
            sauvegarder_tout(patients, &file, abr, boxes, NB_BOX_MAX);
        } else if (choix == 4) {
            int num_box;
            char invite[64];
            afficher_box(boxes, NB_BOX_MAX);
            snprintf(invite, sizeof(invite), "Numero du box a liberer (1-%d) : ", NB_BOX_MAX);
            if (lire_entier_borne(invite, 1, NB_BOX_MAX, &num_box)) {
                liberer_box(boxes, NB_BOX_MAX, num_box, &abr);
                sauvegarder_tout(patients, &file, abr, boxes, NB_BOX_MAX);
            }
        } else if (choix == 5) {
            afficher_box(boxes, NB_BOX_MAX);
        } else if (choix == 6) {
            int id_d, nouv_p;
            if (!lire_entier_borne("ID du dossier en attente : ", 1, 999999, &id_d)) continue;
            if (!lire_entier_borne("Nouvelle priorite (1, 2 ou 3) : ", 1, 3, &nouv_p)) continue;

            if (reclasser_priorite(&file, id_d, nouv_p)) {
                printf("Priorite du dossier #%d mise a jour.\n", id_d);
                sauvegarder_tout(patients, &file, abr, boxes, NB_BOX_MAX);
            } else {
                printf("Dossier #%d introuvable en file d'attente (seuls les dossiers en attente peuvent etre reclasses).\n", id_d);
            }
        } else if (choix == 7) {
            printf("\n--- DOSSIERS DEJA TRAITES (ABR) ---\n");
            filtrer_traites(abr, &patients);
            printf("------------------------------------\n");
        } else if (choix == 8) {
            int id_d;
            if (!lire_entier_borne("ID du dossier a rechercher : ", 1, 999999, &id_d)) continue;
            Dossier* d = rechercher_abr(abr, id_d);
            if (d != NULL) {
                printf("Trouve : Dossier #%d | Patient ID %d | Prio %d | Motif: %s\n",
                       d->id_dossier, d->id_patient, d->priorite, d->motif);
            } else {
                printf("Dossier #%d non trouve dans les archives (utilisez l'option 11 pour suivre un dossier en cours).\n", id_d);
            }
        } else if (choix == 9) {
            int en_consultation = 0;
            for (int i = 0; i < NB_BOX_MAX; i++) {
                if (boxes[i].occupe && boxes[i].dossier != NULL) en_consultation++;
            }
            calculer_bilan(&file, abr);
            printf("Dossiers en cours de consultation (box) : %d\n", en_consultation);
        } else if (choix == 10) {
            sauvegarder_tout(patients, &file, abr, boxes, NB_BOX_MAX);
        } else if (choix == 11) {
            suivre_dossier(&file, boxes, NB_BOX_MAX, abr, patients);
        } else if (choix == 12) {
            afficher_patients(patients);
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
