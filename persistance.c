#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "persistance.h"

/* Formats CSV (separateur ';', sans ligne d'en-tete) :
     patients.csv : id_patient;nom;prenom;age
     dossiers.csv : id_dossier;id_patient;motif;priorite;etat;num_box
   Les fichiers sont cherches dans data/ puis dans le dossier courant. */

#define FICHIER_PATIENTS "patients.csv"
#define FICHIER_DOSSIERS "dossiers.csv"
#define MAX_CHAMPS 8

static FILE* ouvrir_fichier(const char* nom, const char* mode) {
    char chemin[128];
    snprintf(chemin, sizeof(chemin), "data/%s", nom);

    FILE* fp = fopen(chemin, mode);
    if (fp == NULL) {
        fp = fopen(nom, mode);
    }
    return fp;
}

/* Decoupe 'ligne' sur ';' (en conservant les champs vides). Retourne le nombre de champs. */
static int decouper(char* ligne, char* champs[], int max) {
    int n = 0;
    char* debut = ligne;
    while (n < max) {
        champs[n++] = debut;
        char* sep = strchr(debut, ';');
        if (sep == NULL) break;
        *sep = '\0';
        debut = sep + 1;
    }
    return n;
}

/* Convertit un champ en entier ; retourne 0 si le champ n'est pas un nombre valide. */
static int lire_entier(const char* texte, int* sortie) {
    if (texte == NULL || *texte == '\0') return 0;
    char* fin = NULL;
    long v = strtol(texte, &fin, 10);
    if (fin == texte || *fin != '\0') return 0;
    *sortie = (int)v;
    return 1;
}

/* Un ';' ou un retour a la ligne dans un champ texte casserait le CSV. */
static void nettoyer_champ(char* texte) {
    for (size_t i = 0; texte[i] != '\0'; i++) {
        if (texte[i] == ';' || texte[i] == '\n' || texte[i] == '\r') {
            texte[i] = ' ';
        }
    }
}

static void ajouter_patient_fin(ListePatients* liste, Patient* p) {
    if (*liste == NULL) {
        *liste = p;
        return;
    }
    Patient* courant = *liste;
    while (courant->suivant != NULL) courant = courant->suivant;
    courant->suivant = p;
}

static int dossier_deja_present(const FileAttente* file, NoeudABR* abr, int id_dossier) {
    NoeudAttente* courant = file->tete;
    while (courant != NULL) {
        if (courant->dossier->id_dossier == id_dossier) return 1;
        courant = courant->suivant;
    }
    return rechercher_abr(abr, id_dossier) != NULL;
}

/* ------------------------------ SAUVEGARDE ------------------------------ */

static void ecrire_dossier(FILE* fp, const Dossier* d) {
    char motif[sizeof(d->motif)];
    snprintf(motif, sizeof(motif), "%s", d->motif);
    nettoyer_champ(motif);

    fprintf(fp, "%d;%d;%s;%d;%d;%d\n",
            d->id_dossier, d->id_patient, motif, d->priorite, d->etat, d->num_box);
}

static void ecrire_abr(FILE* fp, const NoeudABR* racine, int* compteur) {
    if (racine == NULL) return;
    ecrire_abr(fp, racine->gauche, compteur);
    ecrire_dossier(fp, racine->dossier);
    (*compteur)++;
    ecrire_abr(fp, racine->droite, compteur);
}

void sauvegarder_donnees(ListePatients patients, const FileAttente *file, NoeudABR *abr) {
    int nb_patients = 0;
    int nb_dossiers = 0;

    FILE* fp = ouvrir_fichier(FICHIER_PATIENTS, "w");
    if (fp == NULL) {
        perror("Erreur ouverture patients.csv en ecriture");
        return;
    }
    for (const Patient* p = patients; p != NULL; p = p->suivant) {
        char nom[sizeof(p->nom)];
        char prenom[sizeof(p->prenom)];
        snprintf(nom, sizeof(nom), "%s", p->nom);
        snprintf(prenom, sizeof(prenom), "%s", p->prenom);
        nettoyer_champ(nom);
        nettoyer_champ(prenom);

        fprintf(fp, "%d;%s;%s;%d\n", p->id_patient, nom, prenom, p->age);
        nb_patients++;
    }
    fclose(fp);

    fp = ouvrir_fichier(FICHIER_DOSSIERS, "w");
    if (fp == NULL) {
        perror("Erreur ouverture dossiers.csv en ecriture");
        return;
    }
    /* File d'attente dans l'ordre de passage : le rechargement conserve l'ordre. */
    if (file != NULL) {
        for (const NoeudAttente* n = file->tete; n != NULL; n = n->suivant) {
            ecrire_dossier(fp, n->dossier);
            nb_dossiers++;
        }
    }
    ecrire_abr(fp, abr, &nb_dossiers);
    fclose(fp);

    printf("Donnees sauvegardees (%d patient(s), %d dossier(s)).\n", nb_patients, nb_dossiers);
}

/* ------------------------------- CHARGEMENT ------------------------------ */

static int charger_patients(ListePatients* patients) {
    FILE* fp = ouvrir_fichier(FICHIER_PATIENTS, "r");
    if (fp == NULL) return 0;

    char ligne[256];
    int compteur = 0;

    while (fgets(ligne, sizeof(ligne), fp) != NULL) {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0') continue;

        char* champs[MAX_CHAMPS];
        if (decouper(ligne, champs, MAX_CHAMPS) < 4) continue;

        int id, age;
        if (!lire_entier(champs[0], &id) || !lire_entier(champs[3], &age)) continue; /* en-tete ou ligne invalide */
        if (rechercher_patient(*patients, id) != NULL) continue;                      /* pas de doublon */

        Patient* p = creer_patient(id, champs[1], champs[2], age);
        if (p == NULL) continue;
        ajouter_patient_fin(patients, p);
        compteur++;
    }

    fclose(fp);
    return compteur;
}

static int charger_dossiers(FileAttente* file, NoeudABR** abr) {
    FILE* fp = ouvrir_fichier(FICHIER_DOSSIERS, "r");
    if (fp == NULL) return 0;

    char ligne[512];
    int compteur = 0;

    while (fgets(ligne, sizeof(ligne), fp) != NULL) {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0') continue;

        char* champs[MAX_CHAMPS];
        if (decouper(ligne, champs, MAX_CHAMPS) < 6) continue;

        int id_dossier, id_patient, priorite, etat, num_box;
        if (!lire_entier(champs[0], &id_dossier) || !lire_entier(champs[1], &id_patient) ||
            !lire_entier(champs[3], &priorite)   || !lire_entier(champs[4], &etat) ||
            !lire_entier(champs[5], &num_box)) {
            continue; /* en-tete ou ligne invalide */
        }
        if (dossier_deja_present(file, *abr, id_dossier)) continue; /* pas de doublon */

        Dossier* d = (Dossier*)malloc(sizeof(Dossier));
        if (d == NULL) {
            printf("Erreur d'allocation memoire lors du chargement.\n");
            break;
        }
        memset(d, 0, sizeof(Dossier));
        d->id_dossier = id_dossier;
        d->id_patient = id_patient;
        snprintf(d->motif, sizeof(d->motif), "%s", champs[2]);
        d->priorite = (priorite >= 1 && priorite <= 3) ? priorite : 3;

        if (etat == 2) {
            d->etat = 2;
            d->num_box = -1;
            *abr = inserer_abr(*abr, d);
        } else {
            /* Un dossier "en attente" ou "en cours" au moment de la sauvegarde revient en file. */
            d->etat = 0;
            d->num_box = -1;
            enfiler_priorite(file, d);
        }
        compteur++;
    }

    fclose(fp);
    return compteur;
}

void charger_donnees(ListePatients *patients, FileAttente *file, NoeudABR **abr) {
    if (patients == NULL || file == NULL || abr == NULL) return;

    int nb_patients = charger_patients(patients);
    int nb_dossiers = charger_dossiers(file, abr);

    printf("Donnees chargees (%d patient(s), %d dossier(s)).\n", nb_patients, nb_dossiers);
}
