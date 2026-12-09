#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dossier.h"

/* Lit une ligne complete (espaces autorises). Vide le reste de la ligne si elle est trop longue.
   Retourne 0 en cas de fin de saisie (EOF). */
static int lire_ligne(char* dest, size_t taille) {
    if (fgets(dest, (int)taille, stdin) == NULL) {
        dest[0] = '\0';
        return 0;
    }
    if (strchr(dest, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    dest[strcspn(dest, "\r\n")] = '\0';
    return 1;
}

static void lire_texte_non_vide(const char* invite, char* dest, size_t taille) {
    for (;;) {
        printf("%s", invite);
        if (!lire_ligne(dest, taille)) return;
        if (dest[0] != '\0') return;
        printf("Ce champ ne peut pas etre vide.\n");
    }
}

static int lire_age_valide(void) {
    char tampon[32];
    int age;
    char reste;
    for (;;) {
        printf("Entrez l'age (0-130) : ");
        if (!lire_ligne(tampon, sizeof(tampon))) return 0;
        if (sscanf(tampon, "%d %c", &age, &reste) == 1 && age >= 0 && age <= 130) return age;
        printf("Age invalide.\n");
    }
}

void lier_patient(Dossier* d, int id_patient) {
    if (d != NULL) {
        d->id_patient = id_patient;
    }
}

Dossier* creer_ou_charger_dossier(ListePatients* liste_patients, int id_dossier, int id_patient, const char* motif, int priorite) {
    if (liste_patients == NULL) return NULL;

    Patient* p = rechercher_patient(*liste_patients, id_patient);

    if (p == NULL) {
        char nom[50];
        char prenom[50];

        printf("Nouveau patient (ID %d).\n", id_patient);
        lire_texte_non_vide("Entrez le nom : ", nom, sizeof(nom));
        lire_texte_non_vide("Entrez le prenom : ", prenom, sizeof(prenom));
        int age = lire_age_valide();

        p = creer_patient(id_patient, nom, prenom, age);
        if (p == NULL) return NULL;

        ajouter_patient(liste_patients, p);
    }

    Dossier* d = (Dossier*)malloc(sizeof(Dossier));
    if (d == NULL) {
        printf("Erreur d'allocation memoire pour le dossier.\n");
        return NULL;
    }

    d->id_dossier = id_dossier;
    lier_patient(d, id_patient);

    strncpy(d->motif, motif, sizeof(d->motif) - 1);
    d->motif[sizeof(d->motif) - 1] = '\0';

    d->priorite = (priorite >= 1 && priorite <= 3) ? priorite : 3;
    d->etat = 0;      // En attente
    d->num_box = -1;  // Aucun box assigne

    return d;
}

void maj_etat_dossier(Dossier* d, int nouvel_etat) {
    if (d != NULL && nouvel_etat >= 0 && nouvel_etat <= 2) {
        d->etat = nouvel_etat;
    }
}

int lire_etat(const Dossier* d) {
    if (d == NULL) return -1;
    return d->etat;
}
