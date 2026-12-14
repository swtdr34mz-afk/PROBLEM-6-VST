/* PROBLEM 6 (P67_PLUGIN): the envelope times measured on a Prophet-6 and LFO 1's rate. Shared by the engine
 * (engine.c) and the panel's value readout (PluginProcessor valueText), so both say the same. Needs fastmath.h
 * and the P_* names (engine.h) */
#pragma once
#define ENV_N 8
static const float ENV_PCT[ENV_N] = {0, 14.29f, 28.57f, 42.86f, 57.14f, 71.43f, 85.71f, 100};
static const float ENV_ATT[ENV_N] = {0.002f, 0.046f, 0.125f, 0.291f, 0.688f, 1.62f, 3.127f, 5.014f};
static const float ENV_DEC[ENV_N] = {0.007f, 0.037f, 0.117f, 0.279f, 0.709f, 2.004f, 4.994f, 10.03f};
static const float ENV_REL[ENV_N] = {0.135f, 0.22f, 0.36f, 0.60f, 1.39f, 4.03f, 9.63f, 20.0f};
static float env_tab(const float *t, int v)
{
    float x = (float)v * (100.0f / 127.0f), f;
    int i = 0;
    while (i < ENV_N - 2 && x > ENV_PCT[i + 1])
        i++;
    f = (x - ENV_PCT[i]) / (ENV_PCT[i + 1] - ENV_PCT[i]);
    f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
    return fm_expf(fm_logf(t[i]) + f * (fm_logf(t[i + 1]) - fm_logf(t[i])));
}
static float eng_env_time(int p, int v)   /* the seconds the panel shows (the measured tables) */
{
    return env_tab(p == P_FA || p == P_AA ? ENV_ATT : p == P_FD || p == P_AD ? ENV_DEC : ENV_REL, v);
}
/* LFO 1's rate as two Prophet-6s measured it (C0PYC4T, 2026-12): about linear in Hz through the knob's middle (4.9 Hz at
 * 50 %, 8.6 at 75 %), then into the audio range. (Its slowest end and the top could not be measured: kept as before) */
#define LFO_N 13
static const float LFO_PCT[LFO_N] = {0, 14, 17, 25, 33, 42, 50, 57, 67, 75, 83, 92, 100};
static const float LFO_HZ[LFO_N] = {0.08f, 0.39f, 0.57f, 1.44f, 2.3f, 3.8f, 4.85f, 6.3f, 7.3f, 8.6f, 21.0f, 67.0f, 350.0f};
static float eng_lfo_hz(int p, int v)
{
    if (p == P_LFO_RATE) {
        float pc = (float)v * (100.0f / 127.0f);
        int i = 0;
        while (i < LFO_N - 2 && pc > LFO_PCT[i + 1])
            i++;
        float t = (pc - LFO_PCT[i]) / (LFO_PCT[i + 1] - LFO_PCT[i]);
        return LFO_HZ[i] * fm_expf(t * fm_logf(LFO_HZ[i + 1] / LFO_HZ[i]));
    }
    return 0.05f * fm_exp2f((float)v * (9.2288f / 127.0f));
}
