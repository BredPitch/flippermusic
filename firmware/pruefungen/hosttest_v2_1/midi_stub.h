/* Platzhalter fuer midi.c (run.c, fxtest.c laufen ohne MIDI) */
void ms_midi_send(MsMidi* m, uint32_t due, const uint8_t* b, size_t n) { (void)m; (void)due; (void)b; (void)n; }
bool ms_midi_receive(MsMidi* m, uint8_t* b, uint32_t* pos) { (void)m; (void)b; (void)pos; return false; }
void ms_midi_isr(MsMidi* m, uint32_t play_pos) { (void)m; (void)play_pos; }
