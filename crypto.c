#include "crypto.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>


void deriva_chiave(const char *pwd,uint8_t *key_out){
    uint32_t hash = 0x811C9DC5;
    size_t len = strlen(pwd);

    /*Generazione di una password derivata di 32 byte*/
    for(int j=0; j< KEY_SIZE; j++){
        for(size_t i=0; i<len; i++){
            hash ^= (uint8_t)pwd[i];
            hash *= 0x01000193;
            hash ^= (uint8_t)(j+i); //aggiungiamo del sale per ogni carattere
        }
        key_out[j] = (uint8_t)(hash % 256);
    }
}

void xor_algo(unsigned char *buffer, size_t lunghezza_dati, uint8_t *chiave, unsigned long long posizione_reale) {

    unsigned long long offset_globale;
    for (size_t i = 0; i < lunghezza_dati; i++) {
        offset_globale = posizione_reale + i;
        buffer[i] = buffer[i] ^ chiave[offset_globale % KEY_SIZE];
    }
}


void genera_salt(uint8_t *buffer, size_t size){
    static int inizializzato = 0;
    if(!inizializzato){
        srand(time(NULL));
        inizializzato = 1;
    }
    for(size_t i=0; i< size; i++){
        buffer[i] = rand() % 256;
    }
}