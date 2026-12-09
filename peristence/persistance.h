#ifndef PERSISTANCE_H
#define PERSISTANCE_H

#include "patient.h"
#include "file_attente.h"
#include "abr_dossiers.h"

void sauvegarder_donnees(ListePatients patients, const FileAttente *file, NoeudABR *abr);
void charger_donnees(ListePatients *patients, FileAttente *file, NoeudABR **abr);

#endif 
