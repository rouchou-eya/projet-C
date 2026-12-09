run:
	-taskkill /F /IM urgences_final.exe >nul 2>&1
	gcc -Wall -Wextra -Ipatient -Idossier -Ifile-attente -Iabr main.c patient/patient.c dossier/dossier.c file-attente/file_attente.c abr/abr_dossiers.c box.c stats.c persistance.c -o urgences_final
	./urgences_final.exe
