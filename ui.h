#ifndef UI_H
#define UI_H

#include "patient.h"
#include "file_attente.h"
#include "abr_dossiers.h"
#include "box.h"

/* Initialise la console (UTF-8 / couleurs ANSI) et detecte le mode interactif. */
void ui_init(void);
int ui_est_interactif(void);

/* Controle d'affichage de l'ecran. */
void ui_effacer_ecran(void);
void ui_pause(void);

/* Composants principaux du tableau de bord et du menu. */
void ui_afficher_banniere(void);
void ui_afficher_tableau_bord(const FileAttente* file, const Box boxes[], int nb_box, const NoeudABR* abr);
void ui_afficher_menu(void);
void ui_titre_section(const char* titre);

/* Vues formatees avec badges de couleur. */
void ui_afficher_attente(const FileAttente* file, ListePatients patients);
void ui_afficher_box(const Box boxes[], int nb_box, ListePatients patients);
void ui_afficher_liste_patients(ListePatients patients);

/* Messages de retour utilisateur. */
void ui_msg_succes(const char* msg);
void ui_msg_erreur(const char* msg);
void ui_msg_info(const char* msg);
void ui_invite_choix(void);

/* Libelle et couleur de priorite. */
const char* ui_couleur_priorite(int priorite);
const char* ui_reset_couleur(void);

#endif
