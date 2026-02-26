#ifndef CRYPTO_H
#define CRYPTO_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

// In crypto.h
#define KEY_SIZE 32
#define SALT_SIZE 16

void genera_salt(uint8_t *buffer, size_t size);
void deriva_chiave(const char *pwd, uint8_t *key_out);
void xor_algo(unsigned char *buffer, size_t lunghezza_dati, uint8_t *chiave_derivata, unsigned long long posizione_reale);

#endif