/**
 * MIDI ueber J3 EXT (App 2.4): MIDI-Kabel mit Bauteilen im Kabel, keine Zusatzplatine
 *
 * MIDI OUT: J3 Pin 5 = PB6 (USART1 TX, 31.250 Baud, Open-Drain) -> 10 R -> DIN Pin 5,
 *           +3V3 -> 33 R (0,5 W) -> DIN Pin 4, DIN Pin 2 = GND (MIDI 1.0 Electrical Specification
 *           Update CA-033, 3,3-V-Signalisierung).
 * MIDI IN:  DIN Pin 4 -> 220 R -> H11L1 Pin 1 (Anode), DIN Pin 5 -> H11L1 Pin 2 (Kathode), 1N4148 antiparallel.
 *           H11L1 Pin 6 = +3V3, Pin 5 = GND, Pin 4 = Ausgang -> J3 Pin 3 = PA14, 1k Pull-up nach +3V3,
 *           100 nF zwischen Pin 5 und 6. LED an -> Ausgang LOW (= logisch 0 bei MIDI), Ruhepegel HIGH.
 *
 * Senden:   Der Render-Thread legt Bytes mit dem Zeitpunkt (Sample-Index im Ringpuffer) ab, zu dem sie
 *           hoerbar werden. Der Audio-Interrupt (15.625 Hz) schreibt sie dann in das Sende-FIFO der USART.
 *           So liegen Clock und Noten genau auf dem Klang, unabhaengig von der Pufferlatenz.
 * Empfangen: Die USART-Empfangsleitung PB7 ist der CHAOS-Taster, deshalb Software-UART: jede Flanke an
 *           PA14 loest einen Interrupt aus, der Zeitpunkt kommt vom Zyklenzaehler (DWT, 64 MHz = 2048
 *           Zyklen je Bit). Der Audio-Interrupt schliesst ein Byte ab, wenn danach keine Flanke mehr kommt.
 */
#include "music_studio.h"

#include <stm32wbxx_ll_usart.h>

#define TAG "MsMidi"

#define TX_RING 256u /* Zweierpotenz */
#define RX_RING 128u /* Zweierpotenz */

struct MsMidi {
    volatile bool tx_on;
    volatile bool rx_on;
    /* Senden: schreibt nur der Render-Thread (tx_w), liest nur der Audio-Interrupt (tx_r) */
    uint32_t tx_due[TX_RING];
    uint8_t tx_b[TX_RING];
    volatile uint32_t tx_w;
    volatile uint32_t tx_r;
    volatile uint32_t tx_dropped;
    /* Empfang: Zustand des Software-UART (Flanken-Interrupt und Audio-Interrupt) */
    uint32_t bit_cyc; /* Zyklen je Bit */
    volatile bool rx_busy;
    uint32_t rx_t0; /* Beginn des Startbits (Zyklen) */
    uint8_t rx_k; /* naechster Abtastpunkt 0..9 (0 = Startbit, 1..8 Daten, 9 = Stopbit) */
    uint16_t rx_bits;
    bool rx_level; /* Pegel seit der letzten Flanke */
    /* empfangene Bytes: schreibt der Interrupt, liest der Render-Thread */
    uint8_t rx_b[RX_RING];
    uint32_t rx_pos[RX_RING];
    volatile uint32_t rx_w;
    volatile uint32_t rx_r;
    volatile uint32_t rx_errors;
    volatile uint32_t rx_count;
    volatile uint32_t play_pos; /* zuletzt gespielter Sample-Index (vom Audio-Interrupt) */
};

static inline uint32_t cycles(void) {
    return DWT->CYCCNT;
}

/* ------------------------------------------------------------------ Empfang */
/* Alle Abtastpunkte (Bitmitte) vor dem Zeitpunkt t mit dem bisherigen Pegel belegen */
static void rx_advance(MsMidi* m, uint32_t t) {
    while(m->rx_k < 10u) {
        const uint32_t s = m->rx_t0 + m->rx_k * m->bit_cyc + (m->bit_cyc >> 1);
        if((int32_t)(t - s) <= 0) break;
        if(m->rx_level) m->rx_bits |= (uint16_t)(1u << m->rx_k);
        m->rx_k++;
    }
}

static void rx_finish(MsMidi* m) {
    m->rx_busy = false;
    /* Startbit 0, Stopbit 1, sonst Rahmenfehler */
    if((m->rx_bits & 1u) || !(m->rx_bits & (1u << 9))) {
        m->rx_errors++;
        return;
    }
    const uint32_t w = m->rx_w;
    if(w - m->rx_r >= RX_RING) {
        m->rx_errors++;
        return;
    }
    m->rx_b[w & (RX_RING - 1u)] = (uint8_t)(m->rx_bits >> 1);
    m->rx_pos[w & (RX_RING - 1u)] = m->play_pos;
    m->rx_w = w + 1u;
    m->rx_count++;
}

static void rx_edge(void* ctx) {
    MsMidi* m = ctx;
    const uint32_t t = cycles();
    const bool level = furi_hal_gpio_read(&gpio_swclk);
    FURI_CRITICAL_ENTER();
    if(m->rx_busy) {
        rx_advance(m, t);
        if(m->rx_k >= 10u) rx_finish(m);
    }
    m->rx_level = level;
    if(!m->rx_busy && !level) { /* fallende Flanke ausserhalb eines Bytes = Startbit */
        m->rx_busy = true;
        m->rx_t0 = t;
        m->rx_k = 0;
        m->rx_bits = 0;
    }
    FURI_CRITICAL_EXIT();
}

/* ------------------------------------------------------------------ API */
MsMidi* ms_midi_alloc(void) {
    MsMidi* m = malloc(sizeof(MsMidi));
    memset(m, 0, sizeof(MsMidi));
    m->bit_cyc = furi_hal_cortex_instructions_per_microsecond() * 32u; /* 32 us je Bit */
    return m;
}

void ms_midi_free(MsMidi* m) {
    ms_midi_set_input(m, false);
    free(m);
}

void ms_midi_set_output(MsMidi* m, bool on) {
    m->tx_r = m->tx_w; /* Rest verwerfen */
    m->tx_on = on;
}

void ms_midi_set_input(MsMidi* m, bool on) {
    if(on == m->rx_on) return;
    if(on) {
        m->rx_busy = false;
        m->rx_level = true;
        m->rx_r = m->rx_w;
        furi_hal_gpio_init(&gpio_swclk, GpioModeInterruptRiseFall, GpioPullUp, GpioSpeedVeryHigh);
        furi_hal_gpio_add_int_callback(&gpio_swclk, rx_edge, m);
        m->rx_on = true;
    } else {
        m->rx_on = false;
        furi_hal_gpio_remove_int_callback(&gpio_swclk);
        furi_hal_gpio_init_simple(&gpio_swclk, GpioModeAnalog);
        m->rx_busy = false;
    }
}

bool ms_midi_output_on(MsMidi* m) {
    return m->tx_on;
}

bool ms_midi_input_on(MsMidi* m) {
    return m->rx_on;
}

void ms_midi_send(MsMidi* m, uint32_t due, const uint8_t* b, size_t n) {
    if(!m || !m->tx_on) return;
    uint32_t w = m->tx_w;
    if(TX_RING - (w - m->tx_r) < n) {
        m->tx_dropped++;
        return;
    }
    for(size_t i = 0; i < n; i++) {
        m->tx_due[w & (TX_RING - 1u)] = due;
        m->tx_b[w & (TX_RING - 1u)] = b[i];
        w++;
    }
    __DMB();
    m->tx_w = w;
}

bool ms_midi_receive(MsMidi* m, uint8_t* b, uint32_t* pos) {
    if(!m) return false;
    const uint32_t r = m->rx_r;
    if(r == m->rx_w) return false;
    *b = m->rx_b[r & (RX_RING - 1u)];
    *pos = m->rx_pos[r & (RX_RING - 1u)];
    m->rx_r = r + 1u;
    return true;
}

void ms_midi_isr(MsMidi* m, uint32_t play_pos) {
    m->play_pos = play_pos;
    if(m->tx_on) {
        /* faellige Bytes ins Sende-FIFO (8 Bytes tief) */
        uint32_t r = m->tx_r;
        while(r != m->tx_w && (int32_t)(play_pos - m->tx_due[r & (TX_RING - 1u)]) >= 0 &&
              LL_USART_IsActiveFlag_TXE_TXFNF(USART1)) {
            LL_USART_TransmitData8(USART1, m->tx_b[r & (TX_RING - 1u)]);
            r++;
        }
        m->tx_r = r;
    }
    if(m->rx_on && m->rx_busy) {
        /* Byte endet mit HIGH-Bits ohne folgende Flanke: nach dem Stopbit abschliessen */
        FURI_CRITICAL_ENTER();
        if(m->rx_busy) {
            const uint32_t t = cycles();
            if((int32_t)(t - (m->rx_t0 + 10u * m->bit_cyc)) >= 0) {
                rx_advance(m, t);
                rx_finish(m);
            }
        }
        FURI_CRITICAL_EXIT();
    }
}

void ms_midi_stats(MsMidi* m, uint32_t* rx_bytes, uint32_t* rx_errors, uint32_t* tx_dropped) {
    *rx_bytes = m->rx_count;
    *rx_errors = m->rx_errors;
    *tx_dropped = m->tx_dropped;
}
