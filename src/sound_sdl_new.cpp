 /* 
  * Minimalistic sound.c implementation for gp2x
  * (c) notaz, 2007
  */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#ifndef __SWITCH__
#include <semaphore.h>
#endif
#include <pthread.h>
#include <errno.h>

#include "sysconfig.h"
#include "sysdeps.h"
#include "config.h"
#include "uae.h"
#include "options.h"
#include "memory-uae.h"
#include "debug_uae4all.h"
#include "audio.h"
#include "gensound.h"
#include "sound.h"
#include "custom.h"
#include "menu_config.h"
#include "cdrom.h"
#include "disk_sound.h"
#include "midi_synth.h"

#include "thread.h"
#include <SDL.h>

#ifdef ANDROIDSDL
#include <android/log.h>
#endif

extern unsigned long next_sample_evtime;

int produce_sound=0;
int changed_produce_sound=0;

unsigned int sound_rate=DEFAULT_SOUND_FREQ;

#define SOUND_BUFFERS_COUNT 8
#define SOUND_BUFFERS_MASK (SOUND_BUFFERS_COUNT - 1)
#define SOUND_TARGET_QUEUED 3
static uae_u16 sndbuffer[SOUND_BUFFERS_COUNT][SNDBUFFER_LEN*2+32] UAE4ALL_ALIGN;
unsigned n_callback_sndbuff, n_render_sndbuff;
uae_u16 *sndbufpt = sndbuffer[0];
uae_u16 *render_sndbuff = sndbuffer[0];

extern void gp2x_stop_sound();

#ifdef NO_SOUND


void finish_sound_buffer (void) {  }

int setup_sound (void) { sound_available = 0; return 0; }

void close_sound (void) { }

int init_sound (void) { return 0; }

void pause_sound (void) { }

void resume_sound (void) { }

void uae4all_init_sound(void) { }

void uae4all_play_click(void) { }

void uae4all_pause_music(void) { }

void uae4all_resume_music(void) { }

#else 


static int have_sound = 0;

void sound_default_evtime(void)
{
	int pal = beamcon0 & 0x20;
	if (pal)
		scaled_sample_evtime = (unsigned long)(((uae_u64)MAXHPOS_PAL * MAXVPOS_PAL * VBLANK_HZ_PAL * CYCLE_UNIT + sound_rate / 2) / sound_rate);
	else
		scaled_sample_evtime = (unsigned long)(((uae_u64)MAXHPOS_NTSC * MAXVPOS_NTSC * VBLANK_HZ_NTSC * CYCLE_UNIT + sound_rate / 2) / sound_rate);

	schedule_audio();
}


static int s_oldrate = 0, s_oldbits = 0, s_oldstereo = 0;
static int sound_thread_active = 0, sound_thread_exit = 0;
static uae_sem_t callback_sem = NULL;
static unsigned int snd_wr_seq = 0;
static unsigned int snd_rd_seq = 0;
static int snd_waiting = 0;

#define MIN(X,Y) ((X) < (Y) ? (X) : (Y))

static void sound_thread_mixer(void *ud, Uint8 *stream, int len)
{
	if (sound_thread_exit) return;
	sound_thread_active = 1;

	int channels = mainMenu_soundStereo ? 2 : 1;
	int copied = MIN(mainMenu_soundStereo ? SNDBUFFER_LEN * 2 : SNDBUFFER_LEN, len);
	unsigned int wr = __atomic_load_n(&snd_wr_seq, __ATOMIC_ACQUIRE);
	unsigned int rd = snd_rd_seq;
	unsigned int avail = wr - rd;
	if (avail > 0) {
		if (avail >= SOUND_BUFFERS_COUNT) {
			rd = wr - SOUND_TARGET_QUEUED;
		}
		memcpy(stream, sndbuffer[rd & SOUND_BUFFERS_MASK], copied);
		rd++;
		__atomic_store_n(&snd_rd_seq, rd, __ATOMIC_RELEASE);
		if (copied < len)
			memset(stream + copied, 0, len - copied);
		if ((int)(wr - rd) < SOUND_TARGET_QUEUED && __atomic_exchange_n(&snd_waiting, 0, __ATOMIC_ACQ_REL)) {
			if (callback_sem)
				uae_sem_post(&callback_sem);
		}
	} else {
		memset(stream, 0, len);
		if (__atomic_exchange_n(&snd_waiting, 0, __ATOMIC_ACQ_REL)) {
			if (callback_sem)
				uae_sem_post(&callback_sem);
		}
	}

	cdrom_mix_audio((uae_s16 *)stream, copied / (channels * 2), channels, sound_rate);
	disk_sound_mix((uae_s16 *)stream, copied / (channels * 2), channels, sound_rate);
	midi_synth_mix((int16_t *)stream, copied / (channels * 2), channels, (int)sound_rate);
}

static int gp2x_start_sound(int rate, int bits, int stereo)
{
#ifdef __SWITCH__
	// only stereo, 48kHz supported on Switch
	stereo = 1;
	rate = 48000;
#endif
	
	int frag = 0, buffers, ret;
	unsigned int bsize;
	static int audioOpened = 0;

	// if no settings change, we don't need to do anything
	if (rate == s_oldrate && s_oldbits == bits && s_oldstereo == stereo)
	   return 0;

	if( audioOpened ) {
		// __android_log_print(ANDROID_LOG_INFO, "UAE4ALL2", "UAE tries to open SDL sound device 2 times, ignoring that.");
#if defined(__PSP2__)
		//this allows the user to change sound settings on the fly
		//without having to save config and restart
		//safely stop sound
		SDL_PauseAudio(1);
		sound_thread_exit = 1;
		if (callback_sem)
			uae_sem_post(&callback_sem);
		SDL_Delay(50);
		SDL_CloseAudio();
		sound_thread_exit=0;
#else
		return 0;
#endif
	}

	if (callback_sem) {
		uae_sem_destroy(&callback_sem);
		callback_sem = NULL;
	}
	uae_sem_init(&callback_sem, 0, 0);

	SDL_AudioSpec as;
	memset(&as, 0, sizeof(as));

	// __android_log_print(ANDROID_LOG_INFO, "UAE4ALL2", "Opening audio: rate %d bits %d stereo %d", rate, bits, stereo);
	as.freq = rate;
	as.format = (bits == 8 ? AUDIO_S8 : AUDIO_S16);
	as.channels = (stereo ? 2 : 1);
#ifdef __SWITCH__
	  as.samples = SNDBUFFER_LEN*2 / as.channels / 2;
#else
	if(mainMenu_soundStereo)
	  as.samples = SNDBUFFER_LEN*2 / as.channels / 2;
	else
	  as.samples = SNDBUFFER_LEN / as.channels / 2;
#endif
	as.callback = sound_thread_mixer;
    if (SDL_OpenAudio(&as, NULL) < 0)
        return -1;
    audioOpened = 1;

	s_oldrate = rate; 
	s_oldbits = bits; 
	s_oldstereo = stereo;

	memset(sndbuffer, 0, sizeof(sndbuffer));
	__atomic_store_n(&snd_wr_seq, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&snd_rd_seq, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&snd_waiting, 0, __ATOMIC_RELEASE);
	sndbufpt = render_sndbuff = sndbuffer[0];

	SDL_PauseAudio (0);

	return 0;
}


// this is meant to be called only once on exit
void gp2x_stop_sound(void)
{
	if (sound_thread_exit)
		printf("don't call gp2x_stop_sound more than once!\n");
	if (sound_thread_active)
	{
		printf("stopping sound thread..\n");
		sound_thread_exit = 1;
		if (callback_sem)
			uae_sem_post(&callback_sem);
	}
	SDL_PauseAudio (1);
}

void finish_sound_buffer (void)
{
#if defined(__PSP2__) || defined(__SWITCH__)
	extern int vita_fast_forward;
	if (vita_fast_forward) {
		unsigned int wr = snd_wr_seq;
		unsigned int rd = __atomic_load_n(&snd_rd_seq, __ATOMIC_ACQUIRE);
		if ((int)(wr - rd) < 2) {
			wr++;
			__atomic_store_n(&snd_wr_seq, wr, __ATOMIC_RELEASE);
			sndbufpt = render_sndbuff = sndbuffer[wr & SOUND_BUFFERS_MASK];
		} else {
			sndbufpt = render_sndbuff = sndbuffer[(wr + 1) & SOUND_BUFFERS_MASK];
		}
		return;
	}
#endif
	unsigned int wr = snd_wr_seq;
	unsigned int rd = __atomic_load_n(&snd_rd_seq, __ATOMIC_ACQUIRE);
	if ((int)(wr - rd) < (SOUND_BUFFERS_COUNT - 2)) {
		wr++;
		__atomic_store_n(&snd_wr_seq, wr, __ATOMIC_RELEASE);
		sndbufpt = render_sndbuff = sndbuffer[wr & SOUND_BUFFERS_MASK];
	} else {
		sndbufpt = render_sndbuff = sndbuffer[(wr + 1) & SOUND_BUFFERS_MASK];
	}

	while (!sound_thread_exit) {
		rd = __atomic_load_n(&snd_rd_seq, __ATOMIC_ACQUIRE);
		if ((int)(wr - rd) < SOUND_TARGET_QUEUED)
			break;
		__atomic_store_n(&snd_waiting, 1, __ATOMIC_RELEASE);
		rd = __atomic_load_n(&snd_rd_seq, __ATOMIC_ACQUIRE);
		if ((int)(wr - rd) < SOUND_TARGET_QUEUED) {
			__atomic_store_n(&snd_waiting, 0, __ATOMIC_RELEASE);
			break;
		}
		if (callback_sem) {
			if (SDL_SemWaitTimeout(callback_sem, 25) != 0)
				break;
		} else {
			break;
		}
	}
	__atomic_store_n(&snd_waiting, 0, __ATOMIC_RELEASE);
}


/* Try to determine whether sound is available.  This is only for GUI purposes.  */
int setup_sound (void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : setup_sound");
#endif

	// Android does not like opening sound device several times
	//if (gp2x_start_sound(sound_rate, 16, mainMenu_soundStereo) != 0)
	//    return 0;

#ifdef DEBUG_SOUND
    dbg(" sound.c : ! setup_sound");
#endif
    return 1;
}

static int open_sound (void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : open_sound");
#endif

    if (gp2x_start_sound(sound_rate, 16, mainMenu_soundStereo) != 0)
        return 0;

    disk_sound_init();
    midi_synth_init();
    sound_default_evtime();


    have_sound = 1;
    scaled_sample_evtime_ok = 1;
    sound_available = 1;

#ifdef DEBUG_SOUND
    dbg(" sound.c : ! open_sound");
#endif
    return 1;
}

void close_sound (void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : close_sound");
#endif
    if (!have_sound)
	return;

    // testing shows that reopenning sound device is not a good idea on gp2x (causes random sound driver crashes)
    // we will close it on real exit instead
    //gp2x_stop_sound();
    have_sound = 0;
    disk_sound_shutdown();

#ifdef DEBUG_SOUND
    dbg(" sound.c : ! close_sound");
#endif
}

int init_sound (void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : init_sound");
#endif

    have_sound=open_sound();

#ifdef DEBUG_SOUND
    dbg(" sound.c : ! init_sound");
#endif
    return have_sound;
}

void pause_sound (void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : pause_sound");
#endif

#ifndef __SWITCH__
	// not pausing/unpausing audio fixes savestates on Switch
	SDL_PauseAudio (1);
#endif
    /* nothing to do */

#ifdef DEBUG_SOUND
    dbg(" sound.c : ! pause_sound");
#endif
}

void resume_sound (void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : resume_sound");
#endif

#ifndef __SWITCH__
	// not pausing/unpausing audio fixes savestates on Switch
	SDL_PauseAudio (0);
#endif
    /* nothing to do */

#ifdef DEBUG_SOUND
    dbg(" sound.c : ! resume_sound");
#endif
}

void uae4all_init_sound(void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : uae4all_init_sound");
#endif
#ifdef DEBUG_SOUND
    dbg(" sound.c : ! uae4all_init_sound");
#endif
}

void uae4all_pause_music(void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : pause_music");
#endif
#ifdef DEBUG_SOUND
    dbg(" sound.c : ! pause_music");
#endif
}

void uae4all_resume_music(void)
{
#ifdef DEBUG_SOUND
    dbg("sound.c : resume_music");
#endif
#ifdef DEBUG_SOUND
    dbg(" sound.c : ! resume_music");
#endif
}

void uae4all_play_click(void)
{
}
#endif

