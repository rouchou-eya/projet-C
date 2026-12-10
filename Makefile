CC = gcc
CFLAGS = -Wall -Wextra -Ipatient -Idossier -Ifile-attente -Iabr
SRCS = main.c patient/patient.c dossier/dossier.c file-attente/file_attente.c abr/abr_dossiers.c box.c stats.c persistance.c
HDRS = patient/patient.h dossier/dossier.h file-attente/file_attente.h abr/abr_dossiers.h box.h stats.h persistance.h

ifeq ($(OS),Windows_NT)
	TARGET = urgences_final.exe
else
	TARGET = urgences_final
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
ifeq ($(OS),Windows_NT)
	-taskkill /F /IM $(TARGET) >nul 2>&1
endif
	./$(TARGET)

clean:
	rm -f $(TARGET)
