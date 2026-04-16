#include "liquid.h"
#include <emscripten.h>
#include <math.h>

// Global objects
modemcf mod = NULL;
firinterp_crcf interp = NULL;
nco_crcf oscillator = NULL; 
int current_k = 40;
float complex c_out_internal[4800]; // Allocation for k up to 4800 (10 baud)

EMSCRIPTEN_KEEPALIVE
void init_modem(int k, int delay, float rolloff, float frequency_hz) {
    // 1. Clean up existing objects if re-initializing to prevent leaks
    if (mod) modemcf_destroy(mod);
    if (interp) firinterp_crcf_destroy(interp);
    if (oscillator) nco_crcf_destroy(oscillator);

    current_k = k;
    
    // 2. Create 8PSK Modem
    mod = modemcf_create(LIQUID_MODEM_PSK8);
    
    // 3. Create RRC Interpolator (Pulse Shaper)
    interp = firinterp_crcf_create_prototype(LIQUID_FIRFILT_RRC, current_k, delay, rolloff, 0);

    // 4. Create Oscillator for frequency shifting
    oscillator = nco_crcf_create(LIQUID_NCO);
    
    // Set frequency: (2 * pi * f_center) / f_sample
    // Assumes 48000Hz AudioContext
    float radians_per_sample = (2.0f * M_PI * frequency_hz) / 48000.0f;
    nco_crcf_set_frequency(oscillator, radians_per_sample);
}

EMSCRIPTEN_KEEPALIVE
void get_samples_for_symbol(int symbol_val, float* output_ptr) {
    symbol_val &= 0x07;
    float complex c_sym;

    modemcf_modulate(mod, symbol_val, &c_sym);
    
    // Use the global/static buffer instead of a local stack array
    firinterp_crcf_execute(interp, c_sym, c_out_internal);

    for (int i = 0; i < current_k; i++) {
        float complex c_upconverted;
        nco_crcf_mix_up(oscillator, c_out_internal[i], &c_upconverted);
        nco_crcf_step(oscillator);
        output_ptr[i] = crealf(c_upconverted);
    }
}

EMSCRIPTEN_KEEPALIVE
void cleanup() {
    if (mod) {
        modemcf_destroy(mod);
        mod = NULL;
    }
    if (interp) {
        firinterp_crcf_destroy(interp);
        interp = NULL;
    }
    if (oscillator) {
        nco_crcf_destroy(oscillator);
        oscillator = NULL;
    }
}