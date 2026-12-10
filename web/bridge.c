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

/* Etat global en memoire pendant l'execution du serveur web. */
static ListePatients g_patients = NULL;
static FileAttente g_file;
static NoeudABR* g_abr = NULL;
static Box g_boxes[NB_BOX_MAX];
static int g_initialise = 0;

/* ------------------------- Tampon dynamique JSON ------------------------- */

typedef struct {
    char* data;
    size_t len;
    size_t cap;
} StrBuf;

static int sb_init(StrBuf* sb, size_t initial_cap) {
    sb->data = (char*)malloc(initial_cap);
    if (sb->data == NULL) return 0;
    sb->data[0] = '\0';
    sb->len = 0;
    sb->cap = initial_cap;
    return 1;
}

static int sb_ensure(StrBuf* sb, size_t extra) {
    if (sb->len + extra + 1 <= sb->cap) return 1;
    size_t new_cap = sb->cap * 2;
    while (new_cap < sb->len + extra + 1) new_cap *= 2;
    char* tmp = (char*)realloc(sb->data, new_cap);
    if (tmp == NULL) return 0;
    sb->data = tmp;
    sb->cap = new_cap;
    return 1;
}

static void sb_append(StrBuf* sb, const char* str) {
    size_t slen = strlen(str);
    if (!sb_ensure(sb, slen)) return;
    memcpy(sb->data + sb->len, str, slen);
    sb->len += slen;
    sb->data[sb->len] = '\0';
}

static void sb_appendf(StrBuf* sb, const char* fmt, int val) {
    char tmp[32];
    snprintf(tmp, sizeof(tmp), fmt, val);
    sb_append(sb, tmp);
}

static void sb_append_json_str(StrBuf* sb, const char* str) {
    sb_append(sb, "\"");
    if (str != NULL) {
        for (const unsigned char* p = (const unsigned char*)str; *p != '\0'; p++) {
            unsigned char c = *p;
            if (c == '"') sb_append(sb, "\\\"");
            else if (c == '\\') sb_append(sb, "\\\\");
            else if (c == '\n') sb_append(sb, "\\n");
            else if (c == '\r') sb_append(sb, "\\r");
            else if (c == '\t') sb_append(sb, "\\t");
            else if (c < 0x20) sb_append(sb, " ");
            else {
                char ch[2] = {(char)c, '\0'};
                sb_append(sb, ch);
            }
        }
    }
    sb_append(sb, "\"");
}

/* ------------------------- Helpers metier C ------------------------- */

static int patient_a_dossier_actif(int id_patient) {
    for (const NoeudAttente* c = g_file.tete; c != NULL; c = c->suivant) {
        if (c->dossier->id_patient == id_patient) return 1;
    }
    for (int i = 0; i < NB_BOX_MAX; i++) {
        if (g_boxes[i].occupe && g_boxes[i].dossier != NULL &&
            g_boxes[i].dossier->id_patient == id_patient) {
            return 1;
        }
    }
    return 0;
}

static Dossier* trouver_dossier_partout(int id_dossier) {
    for (const NoeudAttente* c = g_file.tete; c != NULL; c = c->suivant) {
        if (c->dossier->id_dossier == id_dossier) return c->dossier;
    }
    for (int i = 0; i < NB_BOX_MAX; i++) {
        if (g_boxes[i].occupe && g_boxes[i].dossier != NULL &&
            g_boxes[i].dossier->id_dossier == id_dossier) {
            return g_boxes[i].dossier;
        }
    }
    return rechercher_abr(g_abr, id_dossier);
}

static void sauvegarder_tout_interne(void) {
    NoeudAttente noeuds[NB_BOX_MAX];
    NoeudAttente* suivant = g_file.tete;
    int n = 0;

    for (int i = NB_BOX_MAX - 1; i >= 0 && n < NB_BOX_MAX; i--) {
        if (g_boxes[i].occupe && g_boxes[i].dossier != NULL) {
            noeuds[n].dossier = g_boxes[i].dossier;
            noeuds[n].suivant = suivant;
            suivant = &noeuds[n];
            n++;
        }
    }

    FileAttente temporaire;
    temporaire.tete = suivant;
    temporaire.taille = g_file.taille + n;
    sauvegarder_donnees(g_patients, &temporaire, g_abr);
}

static void compter_traites_rec(const NoeudABR* racine, int par_prio[4]) {
    if (racine == NULL) return;
    compter_traites_rec(racine->gauche, par_prio);
    if (racine->dossier != NULL && racine->dossier->etat == 2) {
        int p = racine->dossier->priorite;
        if (p < 1 || p > 3) p = 3;
        par_prio[p]++;
    }
    compter_traites_rec(racine->droite, par_prio);
}

static void append_dossier_json(StrBuf* sb, const Dossier* d, int rang) {
    const Patient* p = rechercher_patient(g_patients, d->id_patient);
    sb_append(sb, "{");
    sb_appendf(sb, "\"id_dossier\":%d,", d->id_dossier);
    sb_appendf(sb, "\"id_patient\":%d,", d->id_patient);
    if (p != NULL) {
        sb_append(sb, "\"nom\":"); sb_append_json_str(sb, p->nom); sb_append(sb, ",");
        sb_append(sb, "\"prenom\":"); sb_append_json_str(sb, p->prenom); sb_append(sb, ",");
        sb_appendf(sb, "\"age\":%d,", p->age);
    } else {
        sb_append(sb, "\"nom\":\"Inconnu\",\"prenom\":\"\",\"age\":0,");
    }
    sb_append(sb, "\"motif\":"); sb_append_json_str(sb, d->motif); sb_append(sb, ",");
    sb_appendf(sb, "\"priorite\":%d,", d->priorite);
    sb_appendf(sb, "\"etat\":%d,", d->etat);
    sb_appendf(sb, "\"num_box\":%d", d->num_box);
    if (rang > 0) {
        sb_appendf(sb, ",\"rang\":%d", rang);
    }
    sb_append(sb, "}");
}

static void append_abr_json(StrBuf* sb, const NoeudABR* racine, int* premier) {
    if (racine == NULL) return;
    append_abr_json(sb, racine->gauche, premier);
    if (racine->dossier != NULL && racine->dossier->etat == 2) {
        if (!*premier) sb_append(sb, ",");
        *premier = 0;
        append_dossier_json(sb, racine->dossier, 0);
    }
    append_abr_json(sb, racine->droite, premier);
}

static char* make_result_json(int ok, const char* message) {
    StrBuf sb;
    if (!sb_init(&sb, 256)) return NULL;
    sb_append(&sb, ok ? "{\"ok\":true,\"message\":" : "{\"ok\":false,\"message\":");
    sb_append_json_str(&sb, message);
    sb_append(&sb, "}");
    return sb.data;
}

/* ------------------------- API exportee pour Flask ------------------------- */

void bridge_free(char* ptr) {
    free(ptr);
}

void bridge_init(void) {
    if (g_initialise) return;
    initialiser_file(&g_file);
    initialiser_box(g_boxes, NB_BOX_MAX);
    charger_donnees(&g_patients, &g_file, &g_abr);
    g_initialise = 1;
}

char* bridge_get_state(void) {
    if (!g_initialise) bridge_init();

    StrBuf sb;
    if (!sb_init(&sb, 4096)) return NULL;

    int attente = compter_en_attente(&g_file, 0);
    int p1 = compter_en_attente(&g_file, 1);
    int p2 = compter_en_attente(&g_file, 2);
    int p3 = compter_en_attente(&g_file, 3);

    int traites_par_prio[4] = {0, 0, 0, 0};
    compter_traites_rec(g_abr, traites_par_prio);
    int traites = traites_par_prio[1] + traites_par_prio[2] + traites_par_prio[3];

    int en_consultation = 0;
    for (int i = 0; i < NB_BOX_MAX; i++) {
        if (g_boxes[i].occupe && g_boxes[i].dossier != NULL) en_consultation++;
    }

    sb_append(&sb, "{");

    /* Statistiques */
    sb_append(&sb, "\"stats\":{");
    sb_appendf(&sb, "\"attente\":%d,", attente);
    sb_appendf(&sb, "\"p1\":%d,", p1);
    sb_appendf(&sb, "\"p2\":%d,", p2);
    sb_appendf(&sb, "\"p3\":%d,", p3);
    sb_appendf(&sb, "\"en_consultation\":%d,", en_consultation);
    sb_appendf(&sb, "\"traites\":%d,", traites);
    sb_appendf(&sb, "\"traites_p1\":%d,", traites_par_prio[1]);
    sb_appendf(&sb, "\"traites_p2\":%d,", traites_par_prio[2]);
    sb_appendf(&sb, "\"traites_p3\":%d,", traites_par_prio[3]);
    sb_appendf(&sb, "\"total\":%d", attente + en_consultation + traites);
    sb_append(&sb, "},");

    /* Boxes */
    sb_append(&sb, "\"boxes\":[");
    for (int i = 0; i < NB_BOX_MAX; i++) {
        if (i > 0) sb_append(&sb, ",");
        sb_append(&sb, "{");
        sb_appendf(&sb, "\"num_box\":%d,", g_boxes[i].num_box);
        sb_appendf(&sb, "\"occupe\":%d,", g_boxes[i].occupe ? 1 : 0);
        sb_append(&sb, "\"dossier\":");
        if (g_boxes[i].occupe && g_boxes[i].dossier != NULL) {
            append_dossier_json(&sb, g_boxes[i].dossier, 0);
        } else {
            sb_append(&sb, "null");
        }
        sb_append(&sb, "}");
    }
    sb_append(&sb, "],");

    /* File d'attente */
    sb_append(&sb, "\"attente\":[");
    int rang = 1;
    for (const NoeudAttente* c = g_file.tete; c != NULL; c = c->suivant) {
        if (rang > 1) sb_append(&sb, ",");
        append_dossier_json(&sb, c->dossier, rang);
        rang++;
    }
    sb_append(&sb, "],");

    /* Dossiers traites (ABR tri infixe) */
    sb_append(&sb, "\"traites\":[");
    int premier = 1;
    append_abr_json(&sb, g_abr, &premier);
    sb_append(&sb, "],");

    /* Patients enregistres */
    sb_append(&sb, "\"patients\":[");
    int p_idx = 0;
    for (const Patient* p = g_patients; p != NULL; p = p->suivant) {
        if (p_idx > 0) sb_append(&sb, ",");
        sb_append(&sb, "{");
        sb_appendf(&sb, "\"id_patient\":%d,", p->id_patient);
        sb_append(&sb, "\"nom\":"); sb_append_json_str(&sb, p->nom); sb_append(&sb, ",");
        sb_append(&sb, "\"prenom\":"); sb_append_json_str(&sb, p->prenom); sb_append(&sb, ",");
        sb_appendf(&sb, "\"age\":%d,", p->age);
        sb_appendf(&sb, "\"actif\":%d", patient_a_dossier_actif(p->id_patient));
        sb_append(&sb, "}");
        p_idx++;
    }
    sb_append(&sb, "]");

    sb_append(&sb, "}");
    return sb.data;
}

char* bridge_enregistrer_arrivee(int id_dossier, int id_patient, const char* nom, const char* prenom, int age, const char* motif, int priorite) {
    if (!g_initialise) bridge_init();

    if (id_dossier < 1 || id_dossier > 999999) {
        return make_result_json(0, "ID du dossier invalide (1-999999).");
    }
    if (trouver_dossier_partout(id_dossier) != NULL) {
        return make_result_json(0, "Un dossier avec cet ID existe deja.");
    }
    if (id_patient < 1 || id_patient > 999999) {
        return make_result_json(0, "ID du patient invalide (1-999999).");
    }
    if (patient_a_dossier_actif(id_patient)) {
        return make_result_json(0, "Ce patient a deja un dossier actif (en attente ou en consultation).");
    }
    if (motif == NULL || motif[0] == '\0') {
        return make_result_json(0, "Le motif d'admission ne peut pas etre vide.");
    }
    if (priorite < 1 || priorite > 3) {
        return make_result_json(0, "Priorite invalide (1 = Critique, 2 = Urgent, 3 = Standard).");
    }

    Patient* existant = rechercher_patient(g_patients, id_patient);
    if (existant == NULL) {
        if (nom == NULL || nom[0] == '\0' || prenom == NULL || prenom[0] == '\0') {
            return make_result_json(0, "Nouveau patient : nom et prenom obligatoires.");
        }
        if (age < 0 || age > 130) {
            return make_result_json(0, "Age invalide (0-130).");
        }
        Patient* nouveau = creer_patient(id_patient, nom, prenom, age);
        if (nouveau == NULL) {
            return make_result_json(0, "Erreur d'allocation memoire pour le patient.");
        }
        ajouter_patient(&g_patients, nouveau);
    }

    Dossier* d = creer_ou_charger_dossier(&g_patients, id_dossier, id_patient, motif, priorite);
    if (d == NULL) {
        return make_result_json(0, "Erreur lors de la creation du dossier.");
    }

    enfiler_priorite(&g_file, d);
    sauvegarder_tout_interne();

    char msg[128];
    snprintf(msg, sizeof(msg), "Dossier #%d ajoute en file d'attente.", d->id_dossier);
    return make_result_json(1, msg);
}

char* bridge_appeler_prochain(void) {
    if (!g_initialise) bridge_init();

    if (g_file.tete == NULL) {
        return make_result_json(0, "Aucun patient en attente.");
    }

    int box_libre = -1;
    for (int i = 0; i < NB_BOX_MAX; i++) {
        if (g_boxes[i].occupe == 0) {
            box_libre = i;
            break;
        }
    }
    if (box_libre == -1) {
        return make_result_json(0, "Tous les box sont occupes. Liberez un box d'abord.");
    }

    Dossier* prochain = defiler_prochain(&g_file);
    int num = affecter_box(g_boxes, NB_BOX_MAX, prochain);
    sauvegarder_tout_interne();

    char msg[128];
    snprintf(msg, sizeof(msg), "Dossier #%d oriente vers le Box %d.", prochain->id_dossier, num);
    return make_result_json(1, msg);
}

char* bridge_liberer_box(int num_box) {
    if (!g_initialise) bridge_init();

    if (num_box < 1 || num_box > NB_BOX_MAX) {
        return make_result_json(0, "Numero de box invalide.");
    }
    int idx = num_box - 1;
    if (g_boxes[idx].occupe == 0 || g_boxes[idx].dossier == NULL) {
        return make_result_json(0, "Ce box est deja libre.");
    }

    int id_d = g_boxes[idx].dossier->id_dossier;
    liberer_box(g_boxes, NB_BOX_MAX, num_box, &g_abr);
    sauvegarder_tout_interne();

    char msg[128];
    snprintf(msg, sizeof(msg), "Box %d libere. Dossier #%d archive comme traite.", num_box, id_d);
    return make_result_json(1, msg);
}

char* bridge_reclasser_priorite(int id_dossier, int nouv_prio) {
    if (!g_initialise) bridge_init();

    if (nouv_prio < 1 || nouv_prio > 3) {
        return make_result_json(0, "Priorite invalide (1, 2 ou 3).");
    }
    if (!reclasser_priorite(&g_file, id_dossier, nouv_prio)) {
        return make_result_json(0, "Dossier introuvable en file d'attente.");
    }
    sauvegarder_tout_interne();

    char msg[128];
    snprintf(msg, sizeof(msg), "Priorite du dossier #%d mise a jour (P%d).", id_dossier, nouv_prio);
    return make_result_json(1, msg);
}

char* bridge_sauvegarder(void) {
    if (!g_initialise) bridge_init();
    sauvegarder_tout_interne();
    return make_result_json(1, "Donnees sauvegardees dans patients.csv et dossiers.csv.");
}
