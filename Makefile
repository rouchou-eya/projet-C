CC = gcc
CFLAGS = -Wall -Wextra -I. -Ipatient -Idossier -Ifile-attente -Iabr
CORE_SRCS = patient/patient.c dossier/dossier.c file-attente/file_attente.c abr/abr_dossiers.c box.c stats.c persistance.c
SRCS = main.c $(CORE_SRCS) ui.c
HDRS = patient/patient.h dossier/dossier.h file-attente/file_attente.h abr/abr_dossiers.h box.h stats.h persistance.h ui.h

ifeq ($(OS),Windows_NT)
	TARGET = urgences_final.exe
	WEB_LIB = web/liburgences.dll
	PYTHON = python
else
	TARGET = urgences_final
	WEB_LIB = web/liburgences.so
	PYTHON = python3
endif

.PHONY: all run web clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

$(WEB_LIB): web/bridge.c $(CORE_SRCS) $(HDRS)
	$(CC) $(CFLAGS) -fPIC -shared web/bridge.c $(CORE_SRCS) -o $(WEB_LIB)

run: $(TARGET)
ifeq ($(OS),Windows_NT)
	-taskkill /F /IM $(TARGET) >nul 2>&1
endif
	./$(TARGET)

web: $(WEB_LIB)
	$(PYTHON) web/server.py

clean:
	rm -f $(TARGET) $(WEB_LIB)
