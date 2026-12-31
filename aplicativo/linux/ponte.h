// O que as duas partes da ponte do Linux dividem.
#pragma once
#include <glib.h>
#include <stdint.h>

// O Blood manda textos em UTF-16, terminados em zero. Quem chama solta o que recebe.
char *de_16(const uint16_t *s);
// Um arquivo que vem com o programa.
char *no_programa(const char *nome);
// O arquivo desta pasta cujo nome começa com o número, ou NULL.
char *arquivo_numerado(const char *pasta, int numero);
