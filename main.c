#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_SIGNATURE "MYCRYPT_V1"
#define SIGNATURE_LEN 10

// Definiamo il token di verifica e la sua lunghezza
#define CHECK_TOKEN "PWD_CHECK" // <--- NUOVO
#define CHECK_LEN 9             // Lunghezza della stringa sopra

// Prototipi
void xor_algo(unsigned char *buffer, size_t lunghezza_dati, char *chiave, unsigned long long posizione_reale);
void stampa_progress_bar(long corrente, long totale);

int main(int argc, char *argv[]) {
    FILE *fin, *fout;
    unsigned char buffer[4096];
    size_t bytes_letti;
    unsigned long long totale_byte_processati = 0;
    long dimensione_totale;
    char header_buffer[SIGNATURE_LEN + 1];
    
    // Buffer per il token di verifica
    char token_buffer[CHECK_LEN + 1]; // <--- NUOVO

    // 1. Controllo Argomenti
    if (argc != 5) {
        printf("Uso: %s <-c|-d> <input> <output> <password>\n", argv[0]);
        return 1;
    }

    // 2. Controllo Modalità
    int mode_encrypt = 0;
    if (strcmp(argv[1], "-c") == 0) {
        mode_encrypt = 1;
    } else if (strcmp(argv[1], "-d") == 0) {
        mode_encrypt = 0;
    } else {
        printf("Errore: Modalità non valida.\n");
        return 1;
    }

    // 3. Apertura File
    fin = fopen(argv[2], "rb");
    if (!fin) {
        printf("Errore input: %s\n", argv[2]);
        return 1;
    }
    fout = fopen(argv[3], "wb");
    if (!fout) {
        printf("Errore output: %s\n", argv[3]);
        fclose(fin); return 1;
    }

    // 4. Gestione Header e Verifica Password
    if (mode_encrypt) {
        // --- CIFRATURA ---
        printf("Fase 1: Scrittura Header...\n");
        fwrite(FILE_SIGNATURE, 1, SIGNATURE_LEN, fout);
        
        // --- NUOVO: Scrittura Token di Verifica Cifrato ---
        printf("Fase 2: Protezione Password...\n");
        // Copiamo il token nel buffer
        strncpy(token_buffer, CHECK_TOKEN, CHECK_LEN);
        
        // Cifriamo il token. 
        // Nota: Offset è 0 perché è il primo dato cifrato che scriviamo
        xor_algo((unsigned char*)token_buffer, CHECK_LEN, argv[4], 0);
        
        // Scriviamo il token cifrato su file
        fwrite(token_buffer, 1, CHECK_LEN, fout);
        
        // IMPORTANTE: Abbiamo già "consumato" CHECK_LEN byte della chiave.
        // Dobbiamo dire al contatore principale di partire da lì.
        totale_byte_processati = CHECK_LEN; 

    } else {
        // --- DECIFRATURA ---
        printf("Fase 1: Controllo Header...\n");

        if (fread(header_buffer, 1, SIGNATURE_LEN, fin) != SIGNATURE_LEN) {
            printf("Errore: File troppo piccolo.\n");
            fclose(fin); fclose(fout); return 1;
        }

        header_buffer[SIGNATURE_LEN] = '\0';
        if (strcmp(header_buffer, FILE_SIGNATURE) != 0) {
            printf("ERRORE: Firma file non valida!\n");
            fclose(fin); fclose(fout); return 1;
        }

        // --- NUOVO: Verifica Password ---
        printf("Fase 2: Verifica Password...\n");
        
        // Leggiamo il blocco dove dovrebbe esserci il token cifrato
        if (fread(token_buffer, 1, CHECK_LEN, fin) != CHECK_LEN) {
            printf("Errore: File corrotto (manca il token).\n");
            fclose(fin); fclose(fout); return 1;
        }
        
        // Decifriamo questo blocco con la password fornita dall'utente
        // Usiamo offset 0, esattamente come abbiamo fatto in cifratura
        xor_algo((unsigned char*)token_buffer, CHECK_LEN, argv[4], 0);
        
        // Aggiungiamo terminatore per il confronto stringhe
        token_buffer[CHECK_LEN] = '\0';
        
        // Confrontiamo: Quello che abbiamo decifrato è uguale a "PWD_CHECK"?
        if (strcmp(token_buffer, CHECK_TOKEN) != 0) {
            printf("\n!!! PASSWORD ERRATA !!!\n");
            printf("Impossibile decifrare il file.\n");
            // Chiudiamo e cancelliamo il file di output vuoto/parziale
            fclose(fin); 
            fclose(fout); 
            remove(argv[3]); 
            return 1;
        }
        
        printf("Password corretta! Procedo...\n");
        // Anche qui, partiamo con l'offset aggiornato
        totale_byte_processati = CHECK_LEN;
    }

    // 5. Setup Barra e Cursore
    fseek(fin, 0, SEEK_END);
    dimensione_totale = ftell(fin);
    
    // Riposizionamento cursore corretto
    if (mode_encrypt) {
        rewind(fin); // Cifratura: leggi file input dall'inizio
    } else {
        // Decifratura: Saltiamo Header (10) + Token (9) = 19 bytes
        fseek(fin, SIGNATURE_LEN + CHECK_LEN, SEEK_SET);
    }
    
    // Nota estetica: sottraiamo l'header dalla dimensione totale visualizzata in decifratura
    long dimensione_dati = mode_encrypt ? dimensione_totale : dimensione_totale - (SIGNATURE_LEN + CHECK_LEN);
    printf("Elaborazione dati: %ld bytes\n", dimensione_dati);

    int ultima_percentuale = -1;

    // 6. Ciclo Principale
    while ((bytes_letti = fread(buffer, 1, sizeof(buffer), fin)) > 0) {
        
        xor_algo(buffer, bytes_letti, argv[4], totale_byte_processati);
        
        fwrite(buffer, 1, bytes_letti, fout);
        
        totale_byte_processati += bytes_letti;
        
        // Barra di caricamento (usiamo dimensione_dati per precisione)
        // Attenzione: in decifratura totale_byte_processati parte già > 0, 
        // quindi sottraiamo l'offset iniziale per la percentuale
        long progress_reale = totale_byte_processati - (mode_encrypt ? 0 : CHECK_LEN);
        
        int percentuale_corrente = (int)((double)progress_reale / dimensione_dati * 100);
        if (percentuale_corrente > ultima_percentuale) {
            stampa_progress_bar(progress_reale, dimensione_dati);
            ultima_percentuale = percentuale_corrente;
        }
    }

    stampa_progress_bar(dimensione_dati, dimensione_dati);
    printf("\nOperazione completata con successo.\n");

    fclose(fin);
    fclose(fout);
    return 0;
}

void xor_algo(unsigned char *buffer, size_t lunghezza_dati, char *chiave, unsigned long long posizione_reale) {
    size_t lunghezza_chiave = strlen(chiave);
    unsigned long long offset_globale;
    for (size_t i = 0; i < lunghezza_dati; i++) {
        offset_globale = posizione_reale + i;
        buffer[i] = buffer[i] ^ chiave[offset_globale % lunghezza_chiave];
    }
}

void stampa_progress_bar(long corrente, long totale) {
    int larghezza_barra = 50;
    if (totale == 0) totale = 1; // Evita divisione per zero
    double percentuale = (double)corrente / totale;
    if (percentuale > 1.0) percentuale = 1.0;
    if (percentuale < 0.0) percentuale = 0.0;
    
    int riempimento = (int)(percentuale * larghezza_barra);
    
    printf("\r[");
    for (int i = 0; i < larghezza_barra; ++i) {
        if (i < riempimento) printf("=");
        else if (i == riempimento) printf(">");
        else printf(" ");
    }
    printf("] %d%%", (int)(percentuale * 100));
    fflush(stdout);
}