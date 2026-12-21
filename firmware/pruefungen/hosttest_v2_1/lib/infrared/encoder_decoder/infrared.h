#pragma once
/* Platzhalter fuer den PC-Test: Decoder erkennt nie etwas (Rohdaten-Fingerabdruck greift) */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef int InfraredProtocol;
typedef struct { InfraredProtocol protocol; uint32_t address; uint32_t command; bool repeat; } InfraredMessage;
typedef struct { int d; } InfraredDecoderHandler;
static InfraredDecoderHandler* infrared_alloc_decoder(void) { return (InfraredDecoderHandler*)calloc(1, sizeof(InfraredDecoderHandler)); }
static void infrared_free_decoder(InfraredDecoderHandler* h) { free(h); }
static const InfraredMessage* infrared_decode(InfraredDecoderHandler* h, bool level, uint32_t d) { (void)h; (void)level; (void)d; return NULL; }
static const InfraredMessage* infrared_check_decoder_ready(InfraredDecoderHandler* h) { (void)h; return NULL; }
static void infrared_reset_decoder(InfraredDecoderHandler* h) { (void)h; }
static const char* infrared_get_protocol_name(InfraredProtocol p) { (void)p; return "?"; }
