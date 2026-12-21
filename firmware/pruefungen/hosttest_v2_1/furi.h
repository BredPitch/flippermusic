#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef int FuriStatus; enum{FuriStatusOk=0,FuriStatusError=-1};
typedef struct{int dummy;} FuriMessageQueue; typedef struct{int d;} FuriThread; typedef int32_t (*FuriThreadCallback)(void*);
typedef enum{FuriThreadPriorityHigh=17} FuriThreadPriority;
static FuriMessageQueue* furi_message_queue_alloc(uint32_t a,uint32_t b){(void)a;(void)b;return calloc(1,sizeof(FuriMessageQueue));}
static void furi_message_queue_free(FuriMessageQueue*q){free(q);} 
/* einfache Queue fuer Tests */
static uint8_t tq[64][8]; static int tq_r=0,tq_w=0;
static FuriStatus furi_message_queue_put(FuriMessageQueue*q,const void*m,uint32_t t){(void)q;(void)t;memcpy(tq[tq_w++%64],m,8);return 0;}
static FuriStatus furi_message_queue_get(FuriMessageQueue*q,void*m,uint32_t t){(void)q;(void)t;if(tq_r==tq_w)return -1;memcpy(m,tq[tq_r++%64],8);return 0;}
static FuriThread* furi_thread_alloc_ex(const char*n,uint32_t s,FuriThreadCallback c,void*x){(void)n;(void)s;(void)c;(void)x;return calloc(1,sizeof(FuriThread));}
static void furi_thread_set_priority(FuriThread*t,FuriThreadPriority p){(void)t;(void)p;}
static void furi_thread_free(FuriThread*t){free(t);} static void furi_thread_start(FuriThread*t){(void)t;} static void furi_thread_join(FuriThread*t){(void)t;}
static void furi_delay_tick(uint32_t t){(void)t;}
#define UNUSED(x) (void)(x)
#define FURI_LOG_E(...)
#define FURI_LOG_I(...)
#define FURI_LOG_D(...)
#define FURI_LOG_W(...) ((void)0)
#define __DMB()
/* ab App 2.2 */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, hi, lo) ((x) > (hi) ? (hi) : ((x) < (lo) ? (lo) : (x)))
static void furi_delay_ms(uint32_t t) { (void)t; }
static void* furi_record_open(const char* n) { (void)n; static int rec; return &rec; }
static void furi_record_close(const char* n) { (void)n; }
#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))
/* ab App 2.7: Speicherabfrage, Wert je Test setzbar */
static size_t mock_free_heap = 1000000;
static size_t memmgr_get_free_heap(void) { return mock_free_heap; }
static size_t memmgr_heap_get_max_free_block(void) { return mock_free_heap; }
