#include "persistance.h"

static void nettoyer_champ(char* texte) {
    if (texte == NULL) {
        return;
    }
    for (size_t i = 0; texte[i] != '\0'; i++) {
        if (texte[i] == ';' || texte[i] == '\n' || texte[i] == '\r') {
            texte[i] = ' ';
        }
    }
}

void initialiser_liste_dossiers(ListeDossiers* liste) {
    if (liste != NULL) {
        liste->tete = NULL;
    }
}

bool ajouter_dossier_liste(ListeDossiers* liste, Dossier d) {
    if (liste == NULL) {
        return false;
    }

    NoeudDossier* nouveau = (NoeudDossier*)malloc(sizeof(NoeudDossier));
    if (nouveau == NULL) {
        perror("Erreur d'allocation memoire pour NoeudDossier");
        return false;
    }
    nouveau->data = d;
    nouveau->suivant = NULL;

    if (liste->tete == NULL) {
        liste->tete = nouveau;
        return true;
    }

    NoeudDossier* courant = liste->tete;
    while (courant->suivant != NULL) {
        courant = courant->suivant;
    }
    courant->suivant = nouveau;
    return true;
}

void liberer_liste_dossiers(ListeDossiers* liste) {
    if (liste == NULL) {
        return;
    }
    NoeudDossier* courant = liste->tete;
    while (courant != NULL) {
        NoeudDossier* suivant = courant->suivant;
        free(courant);
        courant = suivant;
    }
    liste->tete = NULL;
}

bool sauvegarder_dossiers_csv(const char* chemin_fichier, const ListeDossiers* liste) {
    if (chemin_fichier == NULL || liste == NULL) {
        return false;
    }

    FILE* fp = fopen(chemin_fichier, "w");
    if (fp == NULL) {
        perror("Erreur ouverture fichier en ecriture");
        return false;
    }

    fprintf(fp, "id_dossier;id_patient;priorite;etat;motif\n");

    const NoeudDossier* courant = liste->tete;
    while (courant != NULL) {
        Dossier copie = courant->data;
        nettoyer_champ(copie.etat);
        nettoyer_champ(copie.motif);

        fprintf(fp, "%d;%d;%d;%s;%s\n",
                copie.id_dossier,
                copie.id_patient,
                copie.priorite,
                copie.etat[0] != '\0' ? copie.etat : "En attente",
                copie.motif);

        courant = courant->suivant;
    }

    fclose(fp);
    return true;
}

int charger_dossiers_csv(const char* chemin_fichier, ListeDossiers* liste) {
    if (chemin_fichier == NULL || liste == NULL) {
        return -1;
    }

    FILE* fp = fopen(chemin_fichier, "r");
    if (fp == NULL) {
        perror("Erreur ouverture fichier en lecture");
        return -1;
    }

    char ligne[512];
    int compteur = 0;
    bool premiere_ligne = true;

    while (fgets(ligne, sizeof(ligne), fp) != NULL) {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0') {
            continue;
        }

        if (premiere_ligne) {
            premiere_ligne = false;
            if (strncmp(ligne, "id_dossier;", 11) == 0) {
                continue;
            }
        }

        Dossier d;
        memset(&d, 0, sizeof(Dossier));

        char* p1 = strtok(ligne, ";");
        char* p2 = strtok(NULL, ";");
        char* p3 = strtok(NULL, ";");
        char* p4 = strtok(NULL, ";");
        char* p5 = strtok(NULL, "");

        if (p1 == NULL || p2 == NULL || p3 == NULL || p4 == NULL) {
            continue;
        }

        d.id_dossier = atoi(p1);
        d.id_patient = atoi(p2);
        d.priorite = atoi(p3);
        snprintf(d.etat, sizeof(d.etat), "%s", p4);
        snprintf(d.motif, sizeof(d.motif), "%s", p5 != NULL ? p5 : "");

        if (ajouter_dossier_liste(liste, d)) {
            compteur++;
        }
    }

    fclose(fp);
    return compteur;
}
