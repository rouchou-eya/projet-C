#ifndef PATIENT_H
#define PATIENT_H

typedef struct s_patient {
    int id_patient;
    char nom[50];
    char prenom[50];
    int age;
    struct s_patient* suivant;
} Patient;


typedef Patient* ListePatients;

Patient* creer_patient(int id, const char* nom, const char* prenom, int age);
Patient* rechercher_patient(ListePatients liste, int id);
void ajouter_patient(ListePatients* liste, Patient* p);
void afficher_patient(const Patient* p);

#endif
