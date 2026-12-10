#include <stdio.h>
#include <string.h>
#include "ui.h"

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#define ISATTY(fd) _isatty(fd)
#define FILENO(f) _fileno(f)
#else
#include <unistd.h>
#define ISATTY(fd) isatty(fd)
#define FILENO(f) fileno(f)
#endif

#define C_RESET   "\033[0m"
#define C_BOLD    "\033[1m"
#define C_DIM     "\033[2m"
#define C_RED     "\033[1;31m"
#define C_GREEN   "\033[1;32m"
#define C_YELLOW  "\033[1;33m"
#define C_BLUE    "\033[1;34m"
#define C_MAGENTA "\033[1;35m"
#define C_CYAN    "\033[1;36m"
#define C_WHITE   "\033[1;37m"

#define LARGEUR_CADRE 68

static int g_interactif = 1;

void ui_init(void) {
    g_interactif = (ISATTY(FILENO(stdin)) && ISATTY(FILENO(stdout))) ? 1 : 0;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
}

int ui_est_interactif(void) {
    return g_interactif;
}

void ui_effacer_ecran(void) {
    if (g_interactif) {
        printf("\033[2J\033[H");
    }
}

void ui_pause(void) {
    if (!g_interactif) return;
    printf("\n" C_DIM "Appuyez sur Entree pour revenir au menu..." C_RESET);
    fflush(stdout);
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

const char* ui_couleur_priorite(int priorite) {
    switch (priorite) {
        case 1:  return C_RED;
        case 2:  return C_YELLOW;
        default: return C_GREEN;
    }
}

const char* ui_reset_couleur(void) {
    return C_RESET;
}

static const char* libelle_prio_court(int priorite) {
    switch (priorite) {
        case 1:  return "CRITIQUE";
        case 2:  return "URGENT  ";
        default: return "STANDARD";
    }
}

static void repeter_char(const char* ch, int n) {
    for (int i = 0; i < n; i++) printf("%s", ch);
}

static void compter_abr_rec(const NoeudABR* racine, int* total) {
    if (racine == NULL) return;
    compter_abr_rec(racine->gauche, total);
    if (racine->dossier != NULL && racine->dossier->etat == 2) {
        (*total)++;
    }
    compter_abr_rec(racine->droite, total);
}

static void imprimer_entree_menu(const char* num, const char* libelle) {
    int len_num = (int)strlen(num);
    int len_lib = (int)strlen(libelle);
    int pad = LARGEUR_CADRE - 4 - len_num - len_lib;
    if (pad < 0) pad = 0;
    printf(C_CYAN "│" C_RESET "  " C_YELLOW "%s." C_RESET " %s%*s" C_CYAN "│\n" C_RESET,
           num, libelle, pad, "");
}

static void imprimer_categorie_menu(const char* titre) {
    int len = (int)strlen(titre);
    int pad = LARGEUR_CADRE - 2 - len;
    if (pad < 0) pad = 0;
    printf(C_CYAN "│" C_RESET "  " C_BOLD C_BLUE "%s" C_RESET "%*s" C_CYAN "│\n" C_RESET,
           titre, pad, "");
}

static void imprimer_ligne_vide_cadre(void) {
    printf(C_CYAN "│" C_RESET "%*s" C_CYAN "│\n" C_RESET, LARGEUR_CADRE, "");
}

void ui_afficher_banniere(void) {
    printf(C_CYAN "╔");
    repeter_char("═", LARGEUR_CADRE);
    printf("╗\n");
    printf("║" C_WHITE "            URGENCES HOSPITALIERES - TABLEAU DE BORD                " C_CYAN "║\n");
    printf("║" C_DIM   "           Systeme de Gestion des Patients et Dossiers              " C_RESET C_CYAN "║\n");
    printf("╚");
    repeter_char("═", LARGEUR_CADRE);
    printf("╝\n" C_RESET);
}

void ui_afficher_tableau_bord(const FileAttente* file, const Box boxes[], int nb_box, const NoeudABR* abr) {
    int p1 = 0, p2 = 0, p3 = 0, attente = 0;
    if (file != NULL) {
        for (const NoeudAttente* c = file->tete; c != NULL; c = c->suivant) {
            attente++;
            if (c->dossier->priorite == 1) p1++;
            else if (c->dossier->priorite == 2) p2++;
            else p3++;
        }
    }

    int traites = 0;
    compter_abr_rec(abr, &traites);

    int occupe_nb = 0;
    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL) occupe_nb++;
    }

    printf(C_CYAN "┌─ " C_WHITE "ETAT DU SERVICE EN TEMPS REEL " C_CYAN);
    repeter_char("─", LARGEUR_CADRE - 32);
    printf("┐\n" C_RESET);

    printf(C_CYAN "│" C_RESET " Attente: " C_WHITE "%-3d" C_RESET
           " (" C_RED "P1:%-2d" C_RESET " " C_YELLOW "P2:%-2d" C_RESET " " C_GREEN "P3:%-2d" C_RESET ")"
           "   Box: " C_MAGENTA "%d/%d" C_RESET
           "   Traites: " C_CYAN "%-3d" C_RESET "         " C_CYAN "│\n" C_RESET,
           attente, p1, p2, p3, occupe_nb, nb_box, traites);

    printf(C_CYAN "│" C_RESET " ");
    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL) {
            printf("Box %d: " C_RED "[#%04d]" C_RESET "   ",
                   boxes[i].num_box, boxes[i].dossier->id_dossier);
        } else {
            printf("Box %d: " C_GREEN "[LIBRE]" C_RESET "   ", boxes[i].num_box);
        }
    }
    int used = 1 + nb_box * 17;
    int rem = LARGEUR_CADRE - used;
    if (rem > 0) printf("%*s", rem, "");
    printf(C_CYAN "│\n" C_RESET);

    printf(C_CYAN "└");
    repeter_char("─", LARGEUR_CADRE);
    printf("┘\n" C_RESET);
}

void ui_afficher_menu(void) {
    printf(C_CYAN "┌─ " C_WHITE "MENU PRINCIPAL " C_CYAN);
    repeter_char("─", LARGEUR_CADRE - 17);
    printf("┐\n" C_RESET);

    imprimer_categorie_menu("[Admissions & File d'attente]");
    imprimer_entree_menu(" 1", "Enregistrer une arrivee (Patient + Dossier)");
    imprimer_entree_menu(" 2", "Afficher la file d'attente (par priorite)");
    imprimer_entree_menu(" 6", "Reclasser la priorite d'un dossier en attente");
    imprimer_ligne_vide_cadre();

    imprimer_categorie_menu("[Consultations (Box)]");
    imprimer_entree_menu(" 3", "Appeler le prochain patient (Affecter un box)");
    imprimer_entree_menu(" 4", "Liberer un box (Terminer consultation)");
    imprimer_entree_menu(" 5", "Afficher l'etat des box");
    imprimer_ligne_vide_cadre();

    imprimer_categorie_menu("[Dossiers, Archives & Patients]");
    imprimer_entree_menu(" 7", "Consulter les dossiers deja traites (ABR)");
    imprimer_entree_menu(" 8", "Rechercher un dossier traite par ID");
    imprimer_entree_menu("11", "Suivre l'etat d'un dossier (par ID)");
    imprimer_entree_menu("12", "Afficher / rechercher les patients");
    imprimer_ligne_vide_cadre();

    imprimer_categorie_menu("[Service & Systeme]");
    imprimer_entree_menu(" 9", "Afficher les statistiques du service");
    imprimer_entree_menu("10", "Sauvegarder les donnees (CSV)");
    imprimer_entree_menu(" 0", "Sauvegarder et quitter");

    printf(C_CYAN "└");
    repeter_char("─", LARGEUR_CADRE);
    printf("┘\n" C_RESET);
}

void ui_titre_section(const char* titre) {
    int len = (int)strlen(titre);
    int tirets = LARGEUR_CADRE - len - 2;
    if (tirets < 2) tirets = 2;
    printf("\n" C_CYAN "── " C_WHITE "%s " C_CYAN, titre);
    repeter_char("─", tirets);
    printf("\n" C_RESET);
}

void ui_afficher_attente(const FileAttente* file, ListePatients patients) {
    ui_titre_section("FILE D'ATTENTE PAR PRIORITE");
    if (file == NULL || file->tete == NULL) {
        ui_msg_info("La file d'attente est vide.");
        return;
    }

    printf(C_DIM "%-4s %-8s %-22s %-5s %-12s %s\n" C_RESET,
           "#", "Dossier", "Patient", "Age", "Priorite", "Motif");
    repeter_char("─", LARGEUR_CADRE + 2);
    printf("\n");

    const NoeudAttente* courant = file->tete;
    int rang = 1;
    while (courant != NULL) {
        const Dossier* d = courant->dossier;
        const Patient* p = rechercher_patient(patients, d->id_patient);
        char nom_complet[104];
        if (p != NULL) {
            snprintf(nom_complet, sizeof(nom_complet), "%s %s", p->prenom, p->nom);
            printf("%-4d #%-7d %-22.22s %-5d %s[%-8s]" C_RESET "  %s\n",
                   rang, d->id_dossier, nom_complet, p->age,
                   ui_couleur_priorite(d->priorite), libelle_prio_court(d->priorite),
                   d->motif);
        } else {
            snprintf(nom_complet, sizeof(nom_complet), "Patient #%d", d->id_patient);
            printf("%-4d #%-7d %-22.22s %-5s %s[%-8s]" C_RESET "  %s\n",
                   rang, d->id_dossier, nom_complet, "-",
                   ui_couleur_priorite(d->priorite), libelle_prio_court(d->priorite),
                   d->motif);
        }
        courant = courant->suivant;
        rang++;
    }
    printf(C_DIM "Total : %d patient(s) en attente.\n" C_RESET, file->taille);
}

void ui_afficher_box(const Box boxes[], int nb_box, ListePatients patients) {
    ui_titre_section("ETAT DES BOX DE CONSULTATION");
    if (boxes == NULL || nb_box <= 0) {
        ui_msg_info("Aucun box disponible.");
        return;
    }

    for (int i = 0; i < nb_box; i++) {
        if (boxes[i].occupe && boxes[i].dossier != NULL) {
            const Dossier* d = boxes[i].dossier;
            const Patient* p = rechercher_patient(patients, d->id_patient);
            printf("  Box %d : " C_RED "[OCCUPE]" C_RESET "  Dossier #%-5d | ",
                   boxes[i].num_box, d->id_dossier);
            if (p != NULL) {
                printf("%s %s (ID %d) | %s\n", p->prenom, p->nom, p->id_patient, d->motif);
            } else {
                printf("Patient ID %d | %s\n", d->id_patient, d->motif);
            }
        } else {
            printf("  Box %d : " C_GREEN "[LIBRE ]" C_RESET "  Pret pour une consultation\n",
                   boxes[i].num_box);
        }
    }
}

void ui_afficher_liste_patients(ListePatients patients) {
    if (patients == NULL) {
        ui_msg_info("Aucun patient enregistre.");
        return;
    }

    printf(C_DIM "%-8s %-20s %-20s %-5s\n" C_RESET, "ID", "Prenom", "Nom", "Age");
    repeter_char("─", 56);
    printf("\n");

    int total = 0;
    for (const Patient* p = patients; p != NULL; p = p->suivant) {
        printf("#%-7d %-20.20s %-20.20s %d ans\n",
               p->id_patient, p->prenom, p->nom, p->age);
        total++;
    }
    printf(C_DIM "Total : %d patient(s).\n" C_RESET, total);
}

void ui_msg_succes(const char* msg) {
    printf(C_GREEN "[OK] " C_RESET "%s\n", msg);
}

void ui_msg_erreur(const char* msg) {
    printf(C_RED "[ERREUR] " C_RESET "%s\n", msg);
}

void ui_msg_info(const char* msg) {
    printf(C_CYAN "[INFO] " C_RESET "%s\n", msg);
}

void ui_invite_choix(void) {
    printf("\n" C_BOLD C_WHITE "Votre choix (0-12) : " C_RESET);
}
