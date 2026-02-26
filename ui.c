
#include "ui.h"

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
