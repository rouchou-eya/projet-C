#ifndef STATS_H
#define STATS_H

#include "file_attente.h"
#include "abr_dossiers.h"

// Slice 4: Queue & service analytics
int compter_en_attente(FileAttente* file, int priorite_cible);
void calculer_bilan(FileAttente* file, NoeudABR* racine);

#endif
cd