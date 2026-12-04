/***************************************************************************
 * Original code from RockBox
 * was: apps/beep.c
 * Copyright (c) 2011 Michael Sevakis
 * GNU General Public License (version 2+)
 *
 * Software beep generation for keyclicks and edge tones, mixed into the
 * PCM stream. Only built where there is no hardware beeper.
 ****************************************************************************/
#include "config.h"
#include "system.h"
#include "settings/settings.h"
#include "pcm.h"
#include "pcm_mixer.h"
#ifdef HAVE_CS42L55
#include "audiohw.h"
#endif
#include "system/app_util.h"
#include "fixedpoint.h"

/** Beep generation, CPU optimized **/
#include "asm/beep.c"

/* Phase accumulator: beep_phase is a 32-bit fixed-point angle that wraps
 * naturally on overflow, and beep_step is how far it advances per sample.
 * The square wave is then just the sign bit of the phase. */
static uint32_t beep_phase;     /* Phase of square wave generator */
static uint32_t beep_step;      /* Step of square wave generator on each sample */
static uint32_t beep_amplitude; /* Amplitude of square wave generator */
static int beep_count;          /* Number of samples remaining to generate */

#define BEEP_COUNT(fs, duration) ((fs) / 1000 * (duration))

/* Reserve enough static space for keyclick to fit in worst case */
#define BEEP_BUF_COUNT  BEEP_COUNT(PLAY_SAMPR_MAX, KEYCLICK_DURATION)
static int16_t beep_buf[BEEP_BUF_COUNT*2] IBSS_ATTR __attribute__((aligned(4)));

/* Callback to generate the beep frames - also don't want inlining of
   call below in beep_play */
static void __attribute__((noinline))
beep_get_more(const void **start, size_t *size)
{
    int count = beep_count;

    if (count > 0)
    {
        count = MIN(count, BEEP_BUF_COUNT);
        beep_count -= count;
        *start = beep_buf;
        *size = count * 2 * sizeof (int16_t);
        beep_generate((void *)beep_buf, count, &beep_phase,
                      beep_step, beep_amplitude);
    }
}

/* Generates a constant square wave sound with a given frequency in Hertz for
   a duration in milliseconds */
void beep_play(unsigned int frequency, unsigned int duration,
               unsigned int amplitude)
{
    mixer_channel_stop(PCM_MIXER_CHAN_BEEP);

    if (frequency == 0 || duration == 0 || amplitude == 0)
        return;

    if (amplitude > INT16_MAX)
        amplitude = INT16_MAX;

    /* Setup the parameters for the square wave generator */
    uint32_t fout = mixer_get_frequency();
    beep_phase = 0;
    /* frequency/fout as a 32-bit fraction: one full turn of phase per wave */
    beep_step = fp_div(frequency, fout, 32);
    beep_count = BEEP_COUNT(fout, duration);

    /* Optimized routines do XOR with phase sign bit in both channels at once */
    beep_amplitude = amplitude | (amplitude << 16); /* Word:|AMP16|AMP16| */

    /* If it fits - avoid cb overhead */
    const void *start;
    size_t size;

    /* Generate first frame here */
    beep_get_more(&start, &size);

    mixer_channel_set_amplitude(PCM_MIXER_CHAN_BEEP, MIX_AMP_UNITY);
    static struct mixer_play_cbs cbs;
    cbs.get_more = beep_count ? beep_get_more : NULL;
#if defined(HAVE_WM8758) && !defined(SIMULATOR)
    if (mixer_channel_status(PCM_MIXER_CHAN_PLAYBACK) == CHANNEL_STOPPED)
        audiohw_idle_powerup();
#endif
    mixer_channel_play_data(PCM_MIXER_CHAN_BEEP, &cbs, start, size);
#ifdef HAVE_CS42L55
    /* pcmbuf_play_stop() leaves the codec powered down; it leaves PDN_CODEC
     * only with MCLK running, so after the channel starts. */
    if (mixer_channel_status(PCM_MIXER_CHAN_PLAYBACK) == CHANNEL_STOPPED)
        audiohw_idle_powerup();
#endif
}

/* Synthesize a Taptic Engine style mechanical detent click:
 * 1.8 ms dual-component damped impulse combining a solid ~380 Hz physical body
 * with an ultra-brief (~0.5 ms) ~1350 Hz transient attack, zero DC offset. */
void beep_play_taptic(unsigned int amplitude)
{
    mixer_channel_stop(PCM_MIXER_CHAN_BEEP);

    if (amplitude == 0)
        return;
    if (amplitude > INT16_MAX)
        amplitude = INT16_MAX;

    uint32_t fout = mixer_get_frequency();
    int count = (int)((fout * 9) / 5000); /* ~1.8 ms */
    if (count < 12)
        count = 12;
    if (count > BEEP_BUF_COUNT)
        count = BEEP_BUF_COUNT;

    int trans_len = count / 3; /* ~0.6 ms transient attack */
    if (trans_len < 4)
        trans_len = 4;

    uint32_t body_phase = 0;
    uint32_t body_step = fp_div(380, fout, 32);
    uint32_t trans_phase = 0;
    uint32_t trans_step = fp_div(1350, fout, 32);

    for (int i = 0; i < count; i++)
    {
        /* Parabolic sine: x in [-32768..32767] -> wave in [-32768..32767] */
        int32_t bx = (int16_t)(body_phase >> 16);
        int32_t bax = bx < 0 ? -bx : bx;
        int32_t body = (bx * (32768 - bax)) >> 13;

        /* Cubic decay for tight, non-ringing physical body */
        int32_t rem = count - i;
        int32_t env = (rem * rem) / count;
        env = (env * rem) / count;
        int32_t sample = ((body * env) / count) * 3; /* 75% body weight */

        /* Ultra-short crisp attack transient */
        if (i < trans_len)
        {
            int32_t tx = (int16_t)(trans_phase >> 16);
            int32_t tax = tx < 0 ? -tx : tx;
            int32_t trans = (tx * (32768 - tax)) >> 13;
            int32_t trem = trans_len - i;
            int32_t tenv = (trem * trem) / trans_len;
            sample += (trans * tenv) / trans_len; /* 25% transient weight */
            trans_phase += trans_step;
        }

        sample = ((sample >> 2) * (int32_t)amplitude) >> 15;
        if (sample > INT16_MAX)
            sample = INT16_MAX;
        else if (sample < INT16_MIN)
            sample = INT16_MIN;

        int16_t s = (int16_t)sample;
        beep_buf[i * 2]     = s;
        beep_buf[i * 2 + 1] = s;
        body_phase += body_step;
    }

    beep_count = 0;
    mixer_channel_set_amplitude(PCM_MIXER_CHAN_BEEP, MIX_AMP_UNITY);
    static struct mixer_play_cbs cbs;
    cbs.get_more = NULL;
#if defined(HAVE_WM8758) && !defined(SIMULATOR)
    if (mixer_channel_status(PCM_MIXER_CHAN_PLAYBACK) == CHANNEL_STOPPED)
        audiohw_idle_powerup();
#endif
    mixer_channel_play_data(PCM_MIXER_CHAN_BEEP, &cbs, beep_buf,
                            (size_t)count * 2 * sizeof(int16_t));
#ifdef HAVE_CS42L55
    if (mixer_channel_status(PCM_MIXER_CHAN_PLAYBACK) == CHANNEL_STOPPED)
        audiohw_idle_powerup();
#endif
}
