#include <stdlib.h>

#include "crypto.h"
#include "ui.h"

#define FILE_SIGNATURE "MYCRYPT_GIANC"
#define SIGNATURE_LEN 10
#define CHECK_BLOCK_SIZE (SALT_SIZE * 2)

int main(int argc, char *argv[]) {
    FILE *fin, *fout;
    unsigned char buffer[4096];
    size_t bytes_letti;
    unsigned long long totale_byte_processati = 0;
    long dimensione_totale;
    char header_buffer[SIGNATURE_LEN + 1];
    uint8_t chiave_robusta[KEY_SIZE];

    // 1. Controllo Argomenti
    if (argc != 5) {
        printf("Uso: %s <-c|-d> <input> <output> <password>\n", argv[0]);
        return 1;
    }

    // Generiamo la chiave robusta dalla password subito
    deriva_chiave(argv[4], chiave_robusta);

    // 2. Controllo Modalità
    int mode_encrypt = (strcmp(argv[1], "-c") == 0);
    int mode_decrypt = (strcmp(argv[1], "-d") == 0);

    if (!mode_encrypt && !mode_decrypt) {
        printf("Errore: Modalità non valida. Usa -c o -d.\n");
        return 1;
    }

    // 3. Apertura File
    fin = fopen(argv[2], "rb");
    if (!fin) { printf("Errore apertura input: %s\n", argv[2]); return 1; }
    
    fout = fopen(argv[3], "wb");
    if (!fout) { printf("Errore apertura output: %s\n", argv[3]); fclose(fin); return 1; }

    // 4. Gestione Header e Verifica Password
    if (mode_encrypt) {
        // --- CIFRATURA ---
        printf("Fase 1: Scrittura Firma...\n");
        fwrite(FILE_SIGNATURE, 1, SIGNATURE_LEN, fout);
        
        printf("Fase 2: Generazione Salt e Protezione...\n");
        uint8_t salt_originale[SALT_SIZE];
        uint8_t salt_cifrato[SALT_SIZE];

        // Generiamo dati casuali
        genera_salt(salt_originale, SALT_SIZE);
        // Copiamo i dati per cifrarli
        memcpy(salt_cifrato, salt_originale, SALT_SIZE);
        
        xor_algo(salt_cifrato, SALT_SIZE, chiave_robusta, 0);
        
        fwrite(salt_originale, 1, SALT_SIZE, fout);
        fwrite(salt_cifrato, 1, SALT_SIZE, fout);
        
        totale_byte_processati = SALT_SIZE; 

    } else {
        // --- DECIFRATURA ---
        printf("Fase 1: Controllo Firma...\n");
        if (fread(header_buffer, 1, SIGNATURE_LEN, fin) != SIGNATURE_LEN) {
            printf("Errore: File troppo piccolo.\n");
            fclose(fin); fclose(fout); return 1;
        }

        header_buffer[SIGNATURE_LEN] = '\0';
        if (strcmp(header_buffer, FILE_SIGNATURE) != 0) {
            printf("ERRORE: Firma file non valida!\n");
            fclose(fin); fclose(fout); return 1;
        }

        printf("Fase 2: Verifica Password dinamica...\n");
        uint8_t salt_letto[SALT_SIZE];
        uint8_t salt_cifrato_letto[SALT_SIZE];

        if (fread(salt_letto, 1, SALT_SIZE, fin) != SALT_SIZE ||
            fread(salt_cifrato_letto, 1, SALT_SIZE, fin) != SALT_SIZE) {
            printf("Errore: File corrotto (manca il blocco di sicurezza).\n");
            fclose(fin); fclose(fout); return 1;
        }
        
        // Proviamo a decifrare il secondo blocco
        xor_algo(salt_cifrato_letto, SALT_SIZE, chiave_robusta, 0);
        
        // Se la password è corretta, salt_cifrato_letto deve ora essere uguale a salt_letto
        if (memcmp(salt_letto, salt_cifrato_letto, SALT_SIZE) != 0) {
            printf("\n!!! PASSWORD ERRATA !!!\n");
            fclose(fin); fclose(fout); remove(argv[3]); 
            return 1;
        }
        
        printf("Password corretta! Procedo...\n");
        totale_byte_processati = SALT_SIZE;
    }

    // 5. Setup Dimensioni e Cursore
    fseek(fin, 0, SEEK_END);
    dimensione_totale = ftell(fin);
    
    long dimensione_header_totale = SIGNATURE_LEN + CHECK_BLOCK_SIZE;
    long dimensione_dati = mode_encrypt ? dimensione_totale : dimensione_totale - dimensione_header_totale;

    if (mode_encrypt) rewind(fin);
    else fseek(fin, dimensione_header_totale, SEEK_SET);

    printf("Elaborazione dati: %ld bytes\n", dimensione_dati);

    // 6. Ciclo Principale
    int ultima_percentuale = -1;
    while ((bytes_letti = fread(buffer, 1, sizeof(buffer), fin)) > 0) {
        xor_algo(buffer, bytes_letti, chiave_robusta, totale_byte_processati);
        fwrite(buffer, 1, bytes_letti, fout);
        
        totale_byte_processati += bytes_letti;
        
        // Calcolo progresso per la barra
        long progress_reale = totale_byte_processati - SALT_SIZE;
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