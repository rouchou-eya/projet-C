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

![Architecture du projet](architecture.png)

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

Ouvrir un terminal dans le dossier du projet et lancer :

```bash
gcc main.c patient.c dossier.c file_attente.c abr_dossiers.c box.c stats.c persistance.c -o urgences
./urgences
```

*(Sous Windows / PowerShell, lancer `./urgences.exe` à la place de `./urgences`.)*

---

## Fichiers de test inclus
On a ajouté deux petits fichiers pour pouvoir tester directement au démarrage sans tout retaper à la main :
* `patients.csv` : quelques patients déjà enregistrés.
* `dossiers.csv` : des dossiers en attente et d'autres déjà traités.
