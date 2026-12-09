# Gestion des Urgences Hospitalières — Projet C

C'est une application console qui simule la gestion d'un service d'urgences : enregistrer les patients à leur arrivée, gérer l'ordre de passage selon l'urgence, les orienter vers des box de consultation, archiver les dossiers terminés et sauvegarder le tout dans des fichiers `.csv`.

Architecture du projet<img width="1818" height="975" alt="Screenshot 2026-12-08 093222" src="https://github.com/user-attachments/assets/1fa872e6-1b74-4dc4-a97a-caca2ad4fa7d" />



---

## Notre équipe
* **Eya Rouchou** — Patients, Dossiers, File d'attente & Menu principal (`main.c`)
* **Mohamed Elaoud** — Sauvegarde/chargement CSV & Gestion des box
* **Ayhem** — Arbre Binaire de Recherche (dossiers traités) & Statistiques

---

## Comment le projet est organisé

Pour que le programme soit clair et efficace, on a utilisé **3 structures de données** :
1. **Une liste chaînée (`patient.h/.c`)** pour garder la liste des patients enregistrés et éviter de créer des doublons.
2. **Une file de priorité (`file_attente.h/.c`)** pour faire passer les cas les plus graves en premier (`1 = Critique`, `2 = Urgent`, `3 = Standard`), tout en gardant l'ordre d'arrivée (FIFO) pour ceux qui ont la même priorité.
3. **Un arbre binaire de recherche / ABR (`abr_dossiers.h/.c`)** pour stocker les dossiers déjà traités et pouvoir les retrouver rapidement par leur numéro.

---

## Les fichiers du dépôt

* `patient.h` / `patient.c` : ajout, recherche et affichage des patients.
* `dossier.h` / `dossier.c` : création d'un dossier médical et suivi de son état (`0 = En attente`, `1 = En cours`, `2 = Traité`).
* `file_attente.h` / `file_attente.c` : gestion de la file d'attente par priorité + possibilité de changer la priorité d'un patient si son état s'aggrave.
* `abr_dossiers.h` / `abr_dossiers.c` : archivage et consultation des dossiers traités.
* `box.h` / `box.c` : gestion des 3 box de consultation (affecter un patient à un box libre et libérer le box à la fin).
* `stats.h` / `stats.c` : affichage du nombre de patients en attente et du bilan du service.
* `persistance.h` / `persistance.c` : lecture et écriture automatique dans `patients.csv` et `dossiers.csv`.
* `main.c` : le menu principal dans la console et la libération de la mémoire avant de quitter.

---

## Comment compiler et lancer le programme

Ouvrir un terminal **à la racine du projet** (là où se trouve `main.c`) et lancer :

```bash
gcc -Wall -Wextra -Ipatient -Idossier -Ifile-attente -Iabr \
    main.c patient/patient.c dossier/dossier.c file-attente/file_attente.c \
    abr/abr_dossiers.c box.c stats.c persistance.c -o urgences
./urgences
```

*(Sous Windows / PowerShell : mettre la commande `gcc` sur une seule ligne et lancer `./urgences.exe`.)*

---

## Menu de l'application

| N° | Action | Module de l'énoncé |
|----|--------|--------------------|
| 1 | Enregistrer une arrivée (patient + dossier) | Gestion des patients et dossiers / Enregistrement des arrivées |
| 2 | Afficher la file d'attente (par priorité) | Patients en attente selon les priorités |
| 3 | Appeler le prochain patient (affectation à un box) | Appel et passage des patients |
| 4 | Libérer un box (fin de consultation, dossier archivé) | Appel et passage |
| 5 | Afficher l'état des box | Appel et passage |
| 6 | Reclasser la priorité d'un dossier en attente | Module complémentaire 1 |
| 7 | Consulter les dossiers déjà traités (ABR, triés par ID) | Consultation des dossiers traités |
| 8 | Rechercher un dossier traité par ID | Consultation des dossiers traités |
| 9 | Statistiques du service | Production de statistiques |
| 10 | Sauvegarder les données | Persistance |
| 11 | Suivre l'état d'un dossier (en attente / en cours / traité) | Suivi de l'état des dossiers |
| 12 | Afficher / rechercher les patients | Gestion des patients |
| 0 | Sauvegarder et quitter | |

**Contrôles de fiabilité :** toutes les saisies sont validées (entiers bornés, champs non vides, priorité 1 à 3, âge 0 à 130) ; les doublons d'ID de dossier sont refusés ; un patient ne peut pas avoir deux dossiers actifs en même temps ; les allocations et les fichiers sont vérifiés, et toute la mémoire est libérée à la sortie.

---

## Persistance : nos choix

* **Format CSV** (séparateur `;`) : lisible, modifiable dans un tableur ou un éditeur, et simple à lire/écrire avec `fgets` / `fprintf`.
* **Deux fichiers**, un par entité : `data/patients.csv` (`id;nom;prenom;age`) et `data/dossiers.csv` (`id_dossier;id_patient;motif;priorite;etat;num_box`).
* La file d'attente est sauvegardée **dans l'ordre de passage** : au rechargement, la priorité et l'ordre d'arrivée (FIFO) sont retrouvés.
* **Sauvegarde automatique** après chaque modification (nouvelle arrivée, appel d'un patient, libération d'un box, changement de priorité), en plus de l'option 10 et de la sortie par `0` : fermer le terminal ne fait rien perdre.
* Les dossiers traités (`etat = 2`) sont rechargés dans l'ABR ; les dossiers en attente ou en consultation (`etat = 0` ou `1`) reviennent dans la file d'attente.
* Les lignes invalides et les doublons d'ID sont ignorés au chargement.

## Modules complémentaires

1. **Reclassement de priorité** (`reclasser_priorite`) : changer la priorité d'un dossier déjà en attente si l'état du patient évolue.
2. **Gestion des box de consultation** (`box.h/.c`) : 3 box, affectation automatique du prochain patient, libération et archivage du dossier.

---

## Fichiers de test inclus
On a ajouté deux petits fichiers pour pouvoir tester directement au démarrage sans tout retaper à la main :
* `data/patients.csv` : quelques patients déjà enregistrés.
* `data/dossiers.csv` : des dossiers en attente et d'autres déjà traités.
