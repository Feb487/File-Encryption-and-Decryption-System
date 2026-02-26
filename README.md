# MyCrypt V1 - Strumento di Cifratura File Professionale in C

MyCrypt è un'utility a riga di comando per la cifratura e decifratura di file, sviluppata con un focus particolare sulla robustezza algoritmica e la pulizia del codice. Implementa un sistema di derivazione della chiave e verifica dinamica tramite Salt.
## 🚀 Caratteristiche Principali
- **Modularità Avanzata**: Codice diviso in moduli (Core, UI, Controller) per una manutenibilità superiore.
- **Key Stretching (256-bit)**: Converte password utente di qualsiasi lunghezza in una chiave binaria robusta da 32 byte.
- **Verifica con Salt Dinamico**: Utilizza dati casuali per convalidare la password, rendendo ogni file cifrato unico anche se si usa la stessa password.
- **Global Offset XOR**: Algoritmo che gestisce la rotazione della chiave in base alla posizione reale nel file, prevenendo l'analisi delle frequenze.
- **Interfaccia Utente**: Barra di progresso dinamica per monitorare l'elaborazione in tempo reale.

## 🛠️ Compilazione
Il progetto è stato progettato per essere compilato facilmente su sistemi Linux, macOS e Windows (via MinGW/WSL).

*Compilazione tramite Makefile*
```bash
make
```

*Pulizia dei file intermedi*
```bash
make clean
```
## 📖 Guida all'Uso

### Cifratura
```bash
./mycrypt -c file_originale.txt file_cifrato.enc la_tua_password
```

### Decifratura
```bash
./mycrypt -d file_cifrato.enc file_recuperato.txt la_tua_password
```

## 📁 Struttura della Repository

- `main.c`: Gestore del flusso, apertura file e logica di controllo.
- `crypto.c/h`: Motore crittografico (Hashing, XOR, Generazione Salt).
- `ui.c/h`: Modulo per il feedback visivo (Barra di progresso).
- `Makefile`: Script di automazione per la build.

## Dettagli Tecnici: Implementazione e Sicurezza 

## 🔑 Derivazione della Chiave (Key Derivation)
Per evitare che password brevi creino pattern ripetitivi, MyCrypt implementa una funzione di hashing basata su una variante dell'algoritmo **FNV-1a**. 
- **Processo**: La stringa di input viene processata attraverso 32 cicli di trasformazione bit-a-bit (*XOR e moltiplicazioni per costanti prime*). 
- **Risultato**: Una chiave deterministica di **32 byte (256 bit)**. Questo assicura che anche il cambio di un singolo carattere nella password stravolga completamente l'intera chiave finale.
## 🛡️ Verifica Dinamica (Dynamic Salt Challenge) 
A differenza di molti strumenti base che usano una "parola magica" fissa per verificare la password, MyCrypt usa un sistema di sfida casuale: 
1. Durante la cifratura, vengono generati **16 byte casuali** (*Salt*). 
2. Questi byte vengono scritti nel file insieme alla loro versione cifrata. 
3. In fase di decifratura, il programma tenta di decifrare il blocco e usa `memcmp()` per verificare l'identità binaria. Questo rende impossibile l'uso di tabelle pre-computate (*Rainbow Tables*) contro i file cifrati. 
## Gestione della Memoria e Offset 
L'algoritmo di cifratura mantiene la sincronia della chiave attraverso un **Offset Globale**: 
- **Offset 0-15**: Utilizzato per la cifratura del blocco di verifica (Salt). 
- **Offset 16+**: Utilizzato per i dati effettivi del file. 
Questa continuità assicura che la rotazione della chiave (`chiave[posizione % 32]`) non si resetti mai, aumentando la complessità del materiale cifrato. 
## Scelte di Linguaggio 
 **`uint8_t`**: Utilizzato al posto di `char` per garantire portabilità e prevenire errori legati al segno durante le operazioni sui bit.  **`memcmp`**: Scelto al posto di `strcmp` per gestire correttamente i valori nulli (`0x00`) tipici dei dati binari e dei file cifrati.
## ⚖️ Licenza
Distribuito sotto Licenza MIT. Vedere il file `LICENSE` per i dettagli.