#include <furi.h>
#include <furi_hal.h>
#include <gui/gui.h>
#include <expansion/expansion.h>
#define TAG "Leak"
/* 0 PC3, 1 PB3, 2 PB2, 3 PB7 */
static const GpioPin* const btn[4] = {&gpio_ext_pc3, &gpio_ext_pb3, &gpio_ext_pb2, &gpio_usart_rx};
static const GpioPin* const pot[4] = {&gpio_ext_pa6, &gpio_ext_pa4, &gpio_ext_pc1, &gpio_ext_pc0};
static const FuriHalAdcChannel ch[4] = {FuriHalAdcChannel11, FuriHalAdcChannel9, FuriHalAdcChannel2, FuriHalAdcChannel1};
typedef struct { volatile bool stop; volatile bool otg; int pc0, pc3; } St;
static FuriHalAdcHandle* adc;
static int rd(FuriHalAdcChannel c) { return (int)furi_hal_adc_convert_to_voltage(adc, furi_hal_adc_read(adc, c)); }
static void in(const GpioPin* p, GpioPull pull) { furi_hal_gpio_init(p, GpioModeInput, pull, GpioSpeedLow); }
static void an(const GpioPin* p) { furi_hal_gpio_init(p, GpioModeAnalog, GpioPullNo, GpioSpeedLow); }
static void draw(Canvas* c, void* x) {
    St* s = x; char b[40];
    canvas_set_font(c, FontPrimary); canvas_draw_str(c, 2, 12, "RELEASE langsam drehen");
    snprintf(b, sizeof b, "RELEASE %d mV", s->pc0); canvas_draw_str(c, 2, 30, b);
    snprintf(b, sizeof b, "SHIFT %s%d mV", s->pc3 >= 2490 ? ">" : "", s->pc3); canvas_draw_str(c, 2, 46, b);
    canvas_set_font(c, FontSecondary); canvas_draw_str(c, 2, 61, s->otg ? "5V an   Back = Ende" : "5V aus  Back = Ende");
}
static void key(InputEvent* e, void* x) {
    St* s = x; if(e->type != InputTypeShort) return;
    if(e->key == InputKeyBack) s->stop = true;
    if(e->key == InputKeyOk) s->otg = !s->otg;
}
int32_t ms_leak_main(void* p) {
    UNUSED(p); St s = {0};
    Gui* gui = furi_record_open(RECORD_GUI); ViewPort* vp = view_port_alloc();
    view_port_draw_callback_set(vp, draw, &s); view_port_input_callback_set(vp, key, &s);
    gui_add_view_port(gui, vp, GuiLayerFullscreen);
    Expansion* ex = furi_record_open(RECORD_EXPANSION); expansion_disable(ex);
    FuriHalSerialHandle* ser = furi_hal_serial_control_acquire(FuriHalSerialIdUsart);
    adc = furi_hal_adc_acquire();
    furi_hal_adc_configure_ex(adc, FuriHalAdcScale2500, FuriHalAdcClockSync64, FuriHalAdcOversample8, FuriHalAdcSamplingtime247_5);
    bool was_otg = furi_hal_power_is_otg_enabled(), otg = false;
    furi_hal_gpio_init(&gpio_ibutton, GpioModeOutputPushPull, GpioPullNo, GpioSpeedLow);
    while(!s.stop) {
        if(s.otg != otg) { otg = s.otg; if(otg) furi_hal_power_enable_otg(); else if(!was_otg) furi_hal_power_disable_otg(); }
        for(int i = 0; i < 4; i++) { an(pot[i]); if(i < 3 || ser) in(btn[i], GpioPullNo); }
        furi_hal_gpio_write(&gpio_ibutton, false); furi_delay_us(500);
        int d[4], b0[4], low[4][4], led[1];
        for(int i = 0; i < 4; i++) { d[i] = furi_hal_gpio_read(btn[i]); b0[i] = rd(ch[i]); }
        /* Schnellmessung 150 ms: PC3 und PC0 */
        an(btn[0]); furi_delay_us(300);
        int n = 0, m0 = 9999, M0 = 0, m3 = 9999, M3 = 0, at = 0, drops = 0; uint32_t t = furi_get_tick();
        while(furi_get_tick() - t < 150) {
            int c = rd(FuriHalAdcChannel4), a = rd(FuriHalAdcChannel1); n++;
            if(c < m3) { m3 = c; at = a; }
            if(c > M3) M3 = c;
            if(a < m0) m0 = a;
            if(a > M0) M0 = a;
            if(c < 1500) drops++;
            if(n % 16 == 0) furi_delay_tick(1);
        }
        s.pc0 = b0[3]; s.pc3 = m3; view_port_update(vp);
        in(btn[0], GpioPullNo);
        furi_hal_gpio_write(&gpio_ibutton, true); furi_delay_us(500); led[0] = rd(ch[3]); furi_hal_gpio_write(&gpio_ibutton, false);
        /* je eine Tasterleitung auf Masse ziehen (Open Drain) = Tastendruck nachbilden, alle Potis lesen */
        for(int i = 0; i < 4; i++) {
            if(i == 3 && !ser) { for(int k = 0; k < 4; k++) low[i][k] = -1; continue; }
            furi_hal_gpio_write(btn[i], false);
            furi_hal_gpio_init(btn[i], GpioModeOutputOpenDrain, GpioPullNo, GpioSpeedLow);
            furi_delay_us(500);
            for(int k = 0; k < 4; k++) low[i][k] = rd(ch[k]);
            in(btn[i], GpioPullNo); furi_delay_us(300);
        }
        /* PC0 hoch-/runterziehen (intern ~40k): zeigt Quellwiderstand des Schleifers */
        furi_hal_gpio_init(pot[3], GpioModeAnalog, GpioPullUp, GpioSpeedLow); furi_delay_us(500); int up = rd(ch[3]);
        furi_hal_gpio_init(pot[3], GpioModeAnalog, GpioPullDown, GpioSpeedLow); furi_delay_us(500); int dn = rd(ch[3]);
        /* PC0 auf Masse (max. ca. 3 mA ueber R9): faellt SHIFT mit? */
        furi_hal_gpio_write(pot[3], false); furi_hal_gpio_init(pot[3], GpioModeOutputOpenDrain, GpioPullNo, GpioSpeedLow);
        an(btn[0]); furi_delay_us(500); int c3 = rd(FuriHalAdcChannel4); int o0 = rd(ch[0]); an(pot[3]);
        /* Nachbarleitungen einzeln auf Masse, PC3 lesen (nur mit 10k/Pull-up gespeist) */
        static const GpioPin* const nb[6] = {&gpio_ext_pb3, &gpio_ext_pb2, &gpio_ibutton, &gpio_ext_pa7, &gpio_ext_pa6, &gpio_ext_pc1};
        int nv[6]; an(btn[0]);
        for(int i = 0; i < 6; i++) {
            furi_hal_gpio_write(nb[i], false); furi_hal_gpio_init(nb[i], GpioModeOutputOpenDrain, GpioPullNo, GpioSpeedLow);
            furi_delay_us(400); nv[i] = rd(FuriHalAdcChannel4);
            if(i < 2) in(nb[i], GpioPullNo); else if(i > 2) an(nb[i]); else furi_hal_gpio_init(nb[i], GpioModeOutputPushPull, GpioPullNo, GpioSpeedLow);
        }
        /* Kreuzprobe nur mit internen 40k: PC3 runter + PC0 hoch und umgekehrt. Ohne Shield: Bruecke im Flipper? */
        furi_hal_gpio_init(btn[0], GpioModeAnalog, GpioPullDown, GpioSpeedLow); furi_hal_gpio_init(pot[3], GpioModeAnalog, GpioPullUp, GpioSpeedLow);
        furi_delay_ms(1); int xa3 = rd(FuriHalAdcChannel4), xa0 = rd(ch[3]);
        furi_hal_gpio_init(btn[0], GpioModeAnalog, GpioPullUp, GpioSpeedLow); furi_hal_gpio_init(pot[3], GpioModeAnalog, GpioPullDown, GpioSpeedLow);
        furi_delay_ms(1); int xb3 = rd(FuriHalAdcChannel4), xb0 = rd(ch[3]); an(pot[3]); in(btn[0], GpioPullNo);
        FURI_LOG_I(TAG, "N PB3 %d PB2 %d PB14 %d PA7 %d PA6 %d PC1 %d | X 3dn0up PC3 %d PC0 %d 3up0dn PC3 %d PC0 %d", nv[0], nv[1], nv[2], nv[3], nv[4], nv[5], xa3, xa0, xb3, xb0);
        FURI_LOG_I(TAG, "B %d %d %d %d d %d%d%d%d | f n%d PC0 %d..%d PC3 %d..%d at %d drop %d | PC3L %d %d %d %d | PB3L %d %d %d %d | PB2L %d %d %d %d | PB7L %d %d %d %d | LED %d up %d dn %d | PC0L PC3=%d PA6=%d | 5V %d",
            b0[0], b0[1], b0[2], b0[3], d[0], d[1], d[2], d[3], n, m0, M0, m3, M3, at, drops,
            low[0][0], low[0][1], low[0][2], low[0][3], low[1][0], low[1][1], low[1][2], low[1][3],
            low[2][0], low[2][1], low[2][2], low[2][3], low[3][0], low[3][1], low[3][2], low[3][3],
            led[0], up, dn, c3, o0, otg);
        furi_delay_ms(40);
    }
    if(!was_otg) furi_hal_power_disable_otg();
    for(int i = 0; i < 4; i++) { furi_hal_gpio_init_simple(pot[i], GpioModeAnalog); if(i < 3 || ser) furi_hal_gpio_init_simple(btn[i], GpioModeAnalog); }
    furi_hal_gpio_init_simple(&gpio_ibutton, GpioModeAnalog);
    furi_hal_adc_release(adc); if(ser) furi_hal_serial_control_release(ser);
    expansion_enable(ex); furi_record_close(RECORD_EXPANSION);
    gui_remove_view_port(gui, vp); view_port_free(vp); furi_record_close(RECORD_GUI);
    return 0;
}
