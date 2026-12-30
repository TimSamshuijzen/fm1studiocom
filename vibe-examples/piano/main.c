/* main.c - GRAND: a piano for the M-VAVE FM-1.
 *
 * The sound is a modal model of a grand piano. The strength, the decay and the
 * beating of the string partials were measured on recordings of a Yamaha C5: the
 * Salamander Grand Piano by Alexander Holm (CC BY 3.0). The program has no samples:
 * each note is a set of up to 100 decaying vibrations, the hammer's knock on the
 * soundboard, the other strings that ring with it, and the room.
 *
 *   Note keys     play. A MIDI keyboard plays all 88 notes, with velocity and pedal
 *   OCT- OCT+     octave of the note keys (from the lowest A to the highest C)
 *   ENV           sustain pedal: tap it to lock it, or hold it like a pedal
 *   LFO           soft pedal, the same way
 *   PRESETS       which piano
 *   KNOB1 TOUCH   how hard the keys strike     KNOB2 TONE    dark to bright
 *   KNOB3 ROOM    size of the room             KNOB4 RESON   ringing of free strings
 *   SELECT        transpose                    ALGORITHM     tuning of A4
 *   REC           records what you play        PLAY          plays it, and stops
 *   SEQ           plays Bach's Prelude in C
 *   HOME          sound settings back to normal, all notes off
 *   SAVE          keeps the settings and the recording when the FM-1 is off
 */
#include <math.h>
#include <string.h>
#include "fm1.h"

#define BIT(n) (1u << (n))
#define LOWEST 21    /* A0 */
#define HIGHEST 108  /* C8 */

/* ==== The measured piano ==== */

/* Every third note from A0, struck hard. Partials 1 to 12 have six characters: the
 * level and the decay time of one vibration, the same of a second one, how far the
 * two are apart, and their phase and place. The others have one: the level. */
static const char *const strike[30] = {
  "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",
  "DWJbLjXYZV5PVFeTpGqOz0VCoKrJz7zMxHpP",
  "7LFVHiRIWVzNeEeEZUqOuPzgwKuE08",
  "7FNWxbM6hRnXzBzKDuzKzF09",
  "DIeilWiJz0V0g5zVvB",
  "KMPZM9iPe900i9pJz9",
  "DGWXvVpGzPt3",
  "LGQQzAo4zMJs"};

static int digit62(char c) {
  return c <= '9' ? c - '0' : c <= 'Z' ? c - 'A' + 10 : c - 'a' + 36;
}

/* ==== Settings, shared by loop() and audio() ==== */

typedef struct {
  const char *name;
  float soft;     /* softness of the hammer, in steps of loudness */
  float tilt;     /* dB for each kHz */
  float ring;     /* decay time */
  float cents;    /* detuning of the strings of one note */
  float knock;    /* dB */
  float felt;     /* time of the hammer on the string */
  float bass;     /* dB below 120 Hz */
} piano_t;

#define PIANOS 4
static const piano_t pianos[PIANOS] = {
  {"CONCERT GRAND", 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f},
  {"UPRIGHT", 0.15f, -0.6f, 0.62f, 1.5f, 4.0f, 1.1f, -5.0f},
  {"FELT PIANO", 1.0f, -1.6f, 0.75f, 0.6f, 8.0f, 2.4f, -2.0f},
  {"HONKY-TONK", -0.1f, 0.9f, 0.7f, 11.0f, 2.0f, 0.9f, -3.0f},
};

typedef struct {
  uint32_t magic;
  int16_t knob[4];  /* TOUCH 1 to 127, TONE -10 to 10, ROOM and RESON 0 to 20 */
  int16_t piano, tune, transpose, octave;
  uint32_t events;  /* length of the recording */
} settings_t;

#define MAGIC 0x47524431u  /* "GRD" and version 1 */
static const settings_t normal = {MAGIC, {84, 0, 9, 10}, 0, 440, 0, 0, 0};
static volatile settings_t set;

/* Notes and pedals go from loop() to audio() through a ring. */
enum { EV_PEDAL = 0, EV_SOFT = 1, EV_PANIC = 2 };  /* below LOWEST: not a note */
#define RING 128u
static volatile uint16_t ring[RING];
static volatile uint32_t ring_in, ring_out;
static volatile uint32_t blocks;          /* the clock: audio blocks since the start */
static volatile float note_level[128];    /* loudness of each note, for the screen and the LEDs */

/* ==== Sound ====
 *
 * Partials below 4.3 kHz run at a quarter of the sample rate and the others at half
 * of it. Two filters bring the sum up to 44100 Hz. */

#define LO_N (FM1_AUDIO_BLOCK / 4)
#define MI_N (FM1_AUDIO_BLOCK / 2)
#define LO_RATE (FM1_AUDIO_RATE / 4.0f)
#define MI_RATE (FM1_AUDIO_RATE / 2.0f)
#define SPLIT_HZ 4300.0f
#define TOP_HZ 9400.0f
#define PI2 6.2831853f

#define VOICES 18
#define MODES 104
#define MODE_LIMIT 780  /* for all voices: what a real FM-1 can do in time */

typedef struct { float c1, c2, y1, y2, side; } partial_t;  /* y = c1 y1 + c2 y2; right = side * y */
enum { FREE, HELD, PEDALLED, DAMPED, KILLED };
typedef struct {
  int state, note, lo, hi, age;
  float level, rise, env1, env2;
  partial_t m[MODES];  /* first `lo` at LO_RATE, then `hi` at MI_RATE */
} voice_t;
static voice_t voices[VOICES];

static float lo_l[LO_N], lo_r[LO_N], mi_l[MI_N], mi_r[MI_N], tmp_l[MI_N], tmp_r[MI_N];
static float out_l[FM1_AUDIO_BLOCK], out_r[FM1_AUDIO_BLOCK];
static int pedal_down, soft_down;
static uint32_t seed = 1;

static float rnd(void) {  /* 0 to 1 */
  seed = seed * 1664525u + 1013904223u;
  return (float)(seed >> 8) * (1.0f / 16777216.0f);
}
static float from_db(float db) { return expf(db * 0.1151293f); }
static float decay_per_sample(float t60, float rate) { return expf(-6.9078f / (t60 * rate)); }

static void add_mode(voice_t *v, float hz, float level, float t60, float phase, float side) {
  if (hz > TOP_HZ || level < 4e-6f || v->lo + v->hi >= MODES) return;
  int high = hz >= SPLIT_HZ;
  float rate = high ? MI_RATE : LO_RATE;
  float w = PI2 * hz / rate, r = decay_per_sample(t60, rate);
  partial_t *m = &v->m[v->lo + v->hi];
  if (high) {
    v->hi++;
  } else {
    if (v->hi) {  /* the low ones come first */
      *m = v->m[v->lo];
      m = &v->m[v->lo];
    }
    v->lo++;
  }
  m->c1 = 2.0f * r * cosf(w);
  m->c2 = -r * r;
  m->y1 = level * sinf(phase);
  m->y2 = level * sinf(phase - w) / r;
  m->side = side;
}

/* The soundboard: modes that each hammer blow knocks on. */
#define KNOCKS 12
static const float knock_hz[KNOCKS] = {42, 86, 102, 123, 188, 233, 326, 394, 482, 593, 935, 1250};
static const float knock_db[KNOCKS] = {-42, -42, -40, -41, -36, -37, -33, -32, -33, -30, -28, -27};
static const float knock_t60[KNOCKS] = {1.1f, 0.65f, 0.6f, 0.6f, 0.4f, 0.4f, 0.3f, 0.3f, 0.28f, 0.28f, 0.2f, 0.18f};
static partial_t knocks[KNOCKS];
static float knock_sin[KNOCKS];
static int knock_time;
static float noise_env, noise_fall, noise_1, noise_2;

static void knock(float gain, float noise) {
  for (int i = 0; i < KNOCKS; i++)
    knocks[i].y2 -= gain * from_db(knock_db[i]) * knock_sin[i] * (0.6f + 0.8f * rnd()) * (i & 1 ? -1.0f : 1.0f);
  knock_time = 520;
  noise_env += noise;
}

/* Strings that are free while the sustain pedal is down ring with the others. */
#define STRINGS 36
static partial_t strings[STRINGS];
static float strings_out, strings_open;

static void open_strings(int open) {
  float r = decay_per_sample(open ? 4.5f : 0.18f, LO_RATE);
  for (int i = 0; i < STRINGS; i++) {
    float w = PI2 * 440.0f * exp2f((float)(i + 40 - 69) / 12.0f) / LO_RATE;
    strings[i].c1 = 2.0f * r * cosf(w);
    strings[i].c2 = -r * r;
    strings[i].side = sinf(w);
  }
  strings_open = open ? 1.0f : 0.0f;
}

static void damp(voice_t *v, float t60) {
  if (v->state == DAMPED || v->state == KILLED) return;
  v->state = DAMPED;
  for (int i = 0; i < v->lo + v->hi; i++) {
    partial_t *m = &v->m[i];
    float g = decay_per_sample(t60, i < v->lo ? LO_RATE : MI_RATE);
    m->c1 *= g;
    m->c2 *= g * g;
  }
}

/* The dampers: slow on the long strings. The highest strings have none. */
static float damper_time(int note) { return 0.18f + 0.35f * expf((float)(LOWEST - note) * 0.045f); }

static void note_off(int note) {
  for (int i = 0; i < VOICES; i++) {
    voice_t *v = &voices[i];
    if (v->state != HELD || v->note != note) continue;
    if (note >= 90 || pedal_down) {
      v->state = PEDALLED;
    } else {
      damp(v, damper_time(note));
      knock(0.02f, 0.0004f);
    }
  }
}

static void set_pedal(int down) {
  if (down == pedal_down) return;
  pedal_down = down;
  open_strings(down);
  if (!down)
    for (int i = 0; i < VOICES; i++)
      if (voices[i].state == PEDALLED && voices[i].note < 90) damp(&voices[i], damper_time(voices[i].note));
}

static void note_on(int note, int velocity) {
  voice_t *v = 0;
  float least = 1e9f;
  for (int i = 0; i < VOICES; i++) {
    voice_t *u = &voices[i];
    if (u->state != FREE && u->note == note) damp(u, 0.12f);  /* the hammer is on this string again */
    float level = u->state == FREE ? -1.0f : u->state == KILLED ? 0.0f : u->level + (u->age < 20 ? 1.0f : 0.0f);
    if (level < least) { least = level; v = u; }
  }
  const piano_t *p = &pianos[set.piano];
  /* 0 is the blow of the table (velocity 100), and each step up is one much softer */
  float soft = logf(100.0f / (float)velocity) * 1.96f + p->soft + (soft_down ? 0.5f : 0.0f);
  float tilt = p->tilt + 0.32f * (float)set.knob[1];
  float octave = (float)(note - 60) / 12.0f;
  float steep = octave < -2.1f ? 1.3f : octave > 1.8f ? 0.75f : 1.0f - 0.14f * octave;
  float stiff = expf(-8.14f + 1.116f * octave) + expf(-8.52f - 0.1f * (float)(note - 21));
  float o = octave - 0.5f;  /* tuners stretch the octaves */
  float cents = o > 0.0f ? 0.36f * o * o * o + 0.8f * o : 0.45f * o * o * o + 0.6f * o;
  float base = (float)set.tune * exp2f((float)(note - 69) / 12.0f + cents / 1200.0f);
  const char *t = strike[(note - LOWEST + 1) / 3 > 29 ? 29 : (note - LOWEST + 1) / 3];
  float place = 1.0f + 0.25f * (0.5f - (float)(note - LOWEST) / 87.0f);  /* bass left, treble right */
  float apart = p->cents * (0.8f + 0.4f * rnd());

  seed = (uint32_t)note * 7919u + blocks;
  v->state = HELD;
  v->note = note;
  v->lo = v->hi = v->age = 0;
  v->level = 1.0f;
  v->env1 = v->env2 = 0.0f;
  float rise = (0.0007f + 0.0017f * expf(-0.75f * (octave + 2.0f))) * p->felt * (1.0f + 0.1f * (soft > 0.0f ? soft : 0.0f));
  v->rise = 1.0f / (rise * MI_RATE);

  for (int k = 1; *t; k++) {
    float hz = (float)k * base * sqrtf(1.0f + stiff * (float)(k * k));
    if (hz > TOP_HZ) break;
    float khz = hz * 0.001f, bright = khz > 5.0f ? 5.0f : khz;
    float db = -soft * (1.1f + 2.4f * steep * bright) + tilt * bright;
    if (soft > 0.0f) db -= soft * soft * (0.8f + 0.7f * steep * bright);
    if (hz < 120.0f) db += p->bass;
    db += 4.0f;  /* the table starts here */
    float phase = PI2 * rnd(), side;
    if (k <= 12) {
      int code = digit62(t[5]);
      float beat = (float)(digit62(t[4]) - 31);
      beat = beat * fabsf(beat) * 0.006f;
      side = from_db((float)(2 - code / 12) * 4.0f) * (2.0f - place) / place;
      float left = 1.0f / sqrtf(1.0f + side * side);
      float db1 = db - 1.25f * (float)digit62(t[0]), db2 = db - 1.25f * (float)digit62(t[2]);
      float t1 = 0.08f * expf(0.1f * (float)digit62(t[1])), t2 = 0.08f * expf(0.1f * (float)digit62(t[3]));
      if (apart > 5.0f && db2 < db1 - 3.0f) db2 = db1 - 3.0f;
      float bend = apart * 0.000578f * hz;
      add_mode(v, hz - 0.5f * bend, left * from_db(db1), t1 * p->ring, phase, side);
      add_mode(v, hz + beat + 0.5f * bend, left * from_db(db2), t2 * p->ring, phase + (float)(code % 12) * PI2 / 12.0f, side);
      t += 6;
    } else {
      float level = from_db(db - 1.25f * (float)digit62(*t));
      float t60 = expf(2.13f - 0.41f * khz - 0.22f * octave + 0.015f * khz * khz + 0.5f * (rnd() - 0.5f)) * p->ring;
      if (t60 < 0.1f) t60 = 0.1f;
      side = from_db(8.0f * (rnd() - 0.5f)) * (2.0f - place) / place;
      level /= sqrtf(1.0f + side * side);
      if (k <= 30) {
        float beat = 0.15f + 0.5f * rnd() + apart * 0.000578f * hz;
        add_mode(v, hz, level * 0.75f, t60 * 0.7f, phase, side);
        add_mode(v, hz + beat, level * 0.45f, t60 * 1.35f, phase + 1.0f, 1.0f / side);
      } else {
        add_mode(v, hz, level, t60, phase, side);
      }
      t++;
    }
  }
  float blow = from_db(-soft * 4.5f + p->knock);
  knock(blow, 0.012f * from_db(-soft * 7.0f + p->knock * 0.5f + tilt * 2.0f));
}

/* Adds `count` modes to l and r, two at a time. */
static void run_modes(partial_t *m, int count, float *l, float *r, int n) {
  for (; count > 0; count -= 2, m += 2) {
    float a1 = m[0].y1, a2 = m[0].y2, ca = m[0].c1, da = m[0].c2, sa = m[0].side;
    if (count == 1) {
      for (int i = 0; i < n; i++) {
        float y = ca * a1 + da * a2;
        a2 = a1; a1 = y;
        l[i] += y; r[i] += sa * y;
      }
      m[0].y1 = a1; m[0].y2 = a2;
      return;
    }
    float b1 = m[1].y1, b2 = m[1].y2, cb = m[1].c1, db = m[1].c2, sb = m[1].side;
    for (int i = 0; i < n; i += 2) {
      a2 = ca * a1 + da * a2;
      b2 = cb * b1 + db * b2;
      l[i] += a2 + b2;
      r[i] += sa * a2 + sb * b2;
      a1 = ca * a2 + da * a1;
      b1 = cb * b2 + db * b1;
      l[i + 1] += a1 + b1;
      r[i + 1] += sa * a1 + sb * b1;
    }
    m[0].y1 = a1; m[0].y2 = a2;
    m[1].y1 = b1; m[1].y2 = b2;
  }
}

/* Leaves out the modes that nobody can hear any more. */
static void sweep_modes(voice_t *v) {
  int lo = 0, hi = 0, all = v->lo + v->hi;
  float floor2 = v->level * 4e-4f;
  floor2 = floor2 > 2.5e-5f ? floor2 * floor2 : 6.25e-10f;
  for (int i = 0; i < all; i++) {
    partial_t *m = &v->m[i];
    float size2 = m->y1 * m->y1 + m->y2 * m->y2 - m->c1 * m->y1 * m->y2;
    if (size2 < floor2 * (1.0f - 0.25f * m->c1 * m->c1)) continue;
    if (i < v->lo) lo++; else hi++;
    v->m[lo + hi - 1] = *m;
  }
  v->lo = lo;
  v->hi = hi;
}

static void add_voice(voice_t *v, const float *l, const float *r, float *to_l, float *to_r, int n, float rise) {
  float e1 = v->env1, e2 = v->env2, end = 1.0f, step = v->state == KILLED ? -1.0f / (float)n : 0.0f;
  if (e2 > 0.999f && step == 0.0f) {
    for (int i = 0; i < n; i++) { to_l[i] += l[i]; to_r[i] += r[i]; }
    return;
  }
  for (int i = 0; i < n; i++) {
    e1 += (1.0f - e1) * rise;
    e2 += (e1 - e2) * rise;
    end += step;
    to_l[i] += l[i] * e2 * end;
    to_r[i] += r[i] * e2 * end;
  }
}

static void run_voice(voice_t *v) {
  if (v->hi) {
    memset(tmp_l, 0, sizeof tmp_l);
    memset(tmp_r, 0, sizeof tmp_r);
    run_modes(v->m + v->lo, v->hi, tmp_l, tmp_r, MI_N);
    add_voice(v, tmp_l, tmp_r, mi_l, mi_r, MI_N, v->rise);
  }
  memset(tmp_l, 0, LO_N * sizeof(float));
  memset(tmp_r, 0, LO_N * sizeof(float));
  run_modes(v->m, v->lo, tmp_l, tmp_r, LO_N);
  float rise = v->rise * 2.0f;
  if (rise > 0.9f) rise = 0.9f;
  add_voice(v, tmp_l, tmp_r, lo_l, lo_r, LO_N, rise);
  float peak = 0.0f;
  for (int i = 0; i < LO_N; i += 2) {
    float a = fabsf(tmp_l[i]) + fabsf(tmp_r[i]);
    if (a > peak) peak = a;
  }
  if (v->env2 < 0.9995f)
    for (int i = 0; i < LO_N; i++) { v->env1 += (1.0f - v->env1) * rise; v->env2 += (v->env1 - v->env2) * rise; }
  v->level = peak > v->level * 0.9f ? peak : v->level * 0.9f;
  v->age++;
  if ((v->age & 15) == 0) sweep_modes(v);
  if (v->state == KILLED || v->lo + v->hi == 0 || (v->age > 60 && v->level < 1.5e-5f)) v->state = FREE;
}

/* Twice the sample rate: the old samples stay, and a filter makes those between them.
 * `line` holds the last 2 * taps - 1 samples, then the new ones. */
static void twice(float *line, const float *in, int n, const float *tap, int taps, float *out) {
  int old = 2 * taps - 1;
  memcpy(line + old, in, (uint32_t)n * sizeof(float));
  for (int i = 0; i < n; i++) {
    const float *a = line + i + taps - 1, *b = a + 1;
    out[2 * i] += *a;
    float sum = 0.0f;
    for (int k = 0; k < taps; k++) sum += tap[k] * (a[-k] + b[k]);
    out[2 * i + 1] += sum;
  }
  for (int i = 0; i < old; i++) line[i] = line[n + i];
}
static const float tap_lo[6] = {0.62916f, -0.19064f, 0.09391f, -0.04898f, 0.02396f, -0.01105f};
static const float tap_mi[8] = {0.63186f, -0.19827f, 0.10518f, -0.06207f, 0.03694f, -0.02108f, 0.01102f, -0.00569f};
static float line_lo[2][LO_N + 12], line_mi[2][MI_N + 16];

/* The room: eight delays that feed each other. */
#define ROOM_SIZE 9600
static const int16_t room_len[8] = {601, 743, 887, 1049, 1201, 1373, 1559, 1787};
static float room_mem[ROOM_SIZE], room_dull[8], room_gain[8], room_wet;
static int room_at[8], room_knob = -1;

static void run_room(void) {
  int knob = set.knob[2];
  if (knob != room_knob) {
    room_knob = knob;
    float t60 = 0.5f + 0.12f * (float)knob;
    for (int i = 0; i < 8; i++) room_gain[i] = expf(-6.9078f * (float)room_len[i] / (t60 * MI_RATE));
  }
  float want = (float)knob * (0.004f + 0.0009f * (float)knob);
  if (want == 0.0f && room_wet < 1e-4f) return;
  float wet = room_wet, step = (want - wet) * 0.05f / MI_N;
  int base[8];
  for (int i = 0, sum = 0; i < 8; i++) { base[i] = sum; sum += room_len[i]; }
  for (int n = 0; n < MI_N; n++) {
    float x[8], a = mi_l[n] * 0.35f, b = mi_r[n] * 0.35f;
    float sum = 0.0f;
    for (int i = 0; i < 8; i++) {
      float y = room_mem[base[i] + room_at[i]] * room_gain[i];
      room_dull[i] += (y - room_dull[i]) * 0.42f;
      x[i] = room_dull[i];
      sum += x[i];
    }
    sum *= 0.25f;
    for (int i = 0; i < 8; i++) {
      room_mem[base[i] + room_at[i]] = x[i] - sum + (i & 1 ? b : a) + 1e-20f;
      if (++room_at[i] >= room_len[i]) room_at[i] = 0;
    }
    wet += step;
    mi_l[n] += wet * (x[0] - x[2] + x[4] - x[6] + 0.5f * x[1]);
    mi_r[n] += wet * (x[1] - x[3] + x[5] - x[7] + 0.5f * x[0]);
  }
  room_wet = wet;
}

static void take_events(void) {
  for (int notes = 0; ring_out != ring_in && notes < 3; ) {
    int e = ring[ring_out % RING], what = e >> 8, value = e & 255;
    ring_out++;
    if (what == EV_PEDAL) set_pedal(value);
    else if (what == EV_SOFT) soft_down = value;
    else if (what == EV_PANIC) {
      for (int i = 0; i < VOICES; i++) if (voices[i].state != FREE) voices[i].state = KILLED;
    } else if (value) { note_on(what, value); notes++; }
    else note_off(what);
  }
}

/* Too many modes for one block: the quietest voice that no finger holds goes. */
static void keep_in_time(void) {
  int cost = 0, count = 0, quiet = -1;
  float least = 1e9f;
  for (int i = 0; i < VOICES; i++) {
    voice_t *v = &voices[i];
    if (v->state == FREE || v->state == KILLED) continue;
    count++;
    cost += v->lo + 2 * v->hi;
    float level = v->level * (v->state == HELD ? 30.0f : 1.0f) + (v->age < 20 ? 100.0f : 0.0f);
    if (level < least) { least = level; quiet = i; }
  }
  if ((cost > MODE_LIMIT || count > VOICES - 3) && quiet >= 0) voices[quiet].state = KILLED;
}

static float limit_gain = 1.0f;
static const float loud = 0.7f;  /* the level of one note */

void audio(int32_t *out, int frames) {
  take_events();
  keep_in_time();
  memset(lo_l, 0, sizeof lo_l);
  memset(lo_r, 0, sizeof lo_r);
  memset(mi_l, 0, sizeof mi_l);
  memset(mi_r, 0, sizeof mi_r);
  static float seen[128];
  memset(seen, 0, sizeof seen);
  for (int i = 0; i < VOICES; i++) {
    voice_t *v = &voices[i];
    if (v->state == FREE) continue;
    run_voice(v);
    if (v->state != FREE && v->level > seen[v->note]) seen[v->note] = v->level;
  }
  for (int i = LOWEST; i <= HIGHEST; i++) note_level[i] = seen[i];

  /* the free strings */
  if (strings_open > 0.0f || strings_out > 1e-5f) {
    float in[LO_N], gain = strings_open * (float)set.knob[3] * 3.4e-6f;
    for (int i = 0; i < LO_N; i++) in[i] = (lo_l[i] + lo_r[i]) * gain;
    strings_out = 0.0f;
    for (int s = 0; s < STRINGS; s++) {
      float in_gain = strings[s].side, c1 = strings[s].c1, c2 = strings[s].c2, y1 = strings[s].y1, y2 = strings[s].y2;
      float *near = s & 1 ? lo_l : lo_r, *far = s & 1 ? lo_r : lo_l;
      for (int i = 0; i < LO_N; i++) {
        float y = c1 * y1 + c2 * y2 + in[i] * in_gain;
        y2 = y1; y1 = y;
        near[i] += y; far[i] += 0.4f * y;
      }
      strings[s].y1 = y1; strings[s].y2 = y2;
      strings_out += fabsf(y1);
    }
  }
  if (knock_time > 0) {
    if (--knock_time == 0) for (int i = 0; i < KNOCKS; i++) knocks[i].y1 = knocks[i].y2 = 0.0f;
    run_modes(knocks, KNOCKS, lo_l, lo_r, LO_N);
  }

  twice(line_lo[0], lo_l, LO_N, tap_lo, 6, mi_l);
  twice(line_lo[1], lo_r, LO_N, tap_lo, 6, mi_r);
  if (noise_env > 1e-6f)
    for (int i = 0; i < MI_N; i++) {  /* the felt */
      float x = (rnd() - 0.5f) * noise_env;
      noise_env *= noise_fall;
      noise_1 += (x - noise_1) * 0.55f;
      noise_2 += (noise_1 - noise_2) * 0.3f;
      mi_l[i] += noise_1 - noise_2;
      mi_r[i] += noise_1 - noise_2;
    }
  run_room();
  memset(out_l, 0, sizeof out_l);
  memset(out_r, 0, sizeof out_r);
  twice(line_mi[0], mi_l, MI_N, tap_mi, 8, out_l);
  twice(line_mi[1], mi_r, MI_N, tap_mi, 8, out_r);

  /* a limiter for big chords, and a soft edge for its first milliseconds */
  float peak = 0.0f;
  for (int i = 0; i < frames; i++) {
    float a = fabsf(out_l[i]), b = fabsf(out_r[i]);
    if (a > peak) peak = a;
    if (b > peak) peak = b;
  }
  peak *= loud;
  float want = peak > 0.8f ? 0.8f / peak : 1.0f, gain = limit_gain, step;
  if (want < gain) step = (want - gain) / 48.0f;
  else step = (want - gain) * 0.02f / (float)frames;
  int ramp = want < gain ? 48 : frames;
  for (int i = 0; i < frames; i++) {
    if (i < ramp) gain += step;
    for (int side = 0; side < 2; side++) {
      float x = (side ? out_r[i] : out_l[i]) * loud * gain;
      float a = fabsf(x);
      if (a > 0.8f) {
        a = 0.8f + 0.17f * (a - 0.8f) / (a - 0.8f + 0.17f);
        x = x < 0.0f ? -a : a;
      }
      *out++ = (int32_t)(x * (float)FM1_AUDIO_MAX);
    }
  }
  limit_gain = gain;
  blocks++;
}

static void setup_sound(void) {
  for (int i = 0; i < KNOCKS; i++) {
    float w = PI2 * knock_hz[i] / LO_RATE, r = decay_per_sample(knock_t60[i], LO_RATE);
    knocks[i].c1 = 2.0f * r * cosf(w);
    knocks[i].c2 = -r * r;
    knocks[i].side = i & 1 ? 0.75f : 1.3f;
    knock_sin[i] = sinf(w);
  }
  noise_fall = decay_per_sample(0.07f, MI_RATE);
  open_strings(0);
}

/* ==== Playing: the keys, MIDI, the recorder and Bach ==== */

enum { FROM_BUTTON = 1, FROM_MIDI = 2, FROM_PLAYER = 4 };

typedef struct { uint16_t wait; uint8_t what, value; } event_t;  /* wait: blocks since the one before */
#define EVENTS 1920u  /* two slots of the store */
#define EVENTS_IN_SLOT (FM1_STORE_MAX / sizeof(event_t))
static event_t take[EVENTS];
static uint32_t take_length, rec_last, rec_start;
static int recording, rec_notes;  /* the recording has notes, not only a pedal */

enum { NOTHING, TAKE, BACH };
static int playing;
static uint32_t play_at, play_next, play_start, beat_start;
static uint8_t player_notes[128];  /* 1 while the player holds the note */
static uint8_t down[128];          /* how many hands, MIDI keys and players hold it */
static int pedal_from, soft_from;

static const char *message;
static uint32_t message_until;

static void say(const char *text) {
  message = text;
  message_until = blocks + 300;
}

static void send(int what, int value) {
  if (ring_in - ring_out >= RING) return;
  ring[ring_in % RING] = (uint16_t)(what << 8 | value);
  ring_in++;
}

static void stop_recording(void) {
  if (!recording) return;
  recording = 0;
  if (!rec_notes) take_length = 0;
  say(take_length ? "RECORDED. PRESS PLAY" : "NOTHING RECORDED");
}

static void record(int what, int value) {
  if (!recording) return;
  if (!rec_notes) rec_last = rec_start = blocks;  /* it starts with the first note */
  if (what >= LOWEST) rec_notes = 1;
  uint32_t wait = blocks - rec_last;
  take[take_length++] = (event_t){(uint16_t)(wait > 65535 ? 65535 : wait), (uint8_t)what, (uint8_t)value};
  rec_last = blocks;
  if (take_length == EVENTS) stop_recording();
}

static void note(int n, int velocity, int from) {
  if (n < LOWEST || n > HIGHEST) return;
  if (velocity) down[n]++;
  else if (down[n]) down[n]--;
  if (from != FROM_PLAYER) record(n, velocity);
  if (velocity || !down[n]) send(n, velocity);
}

static void pedal(int which, int from, int on) {
  int *bits = which == EV_PEDAL ? &pedal_from : &soft_from;
  int before = *bits, after = on ? before | from : before & ~from;
  *bits = after;
  if (!(before & 3) != !(after & 3)) record(which, (after & 3) != 0);
  if (!before != !after) send(which, after != 0);
}

static void stop_playing(void) {
  if (!playing) return;
  playing = NOTHING;
  for (int n = LOWEST; n <= HIGHEST; n++)
    if (player_notes[n]) { player_notes[n] = 0; note(n, 0, FROM_PLAYER); }
  pedal(EV_PEDAL, FROM_PLAYER, 0);
  pedal(EV_SOFT, FROM_PLAYER, 0);
}

static void player_note(int n, int velocity) {
  if (player_notes[n]) note(n, 0, FROM_PLAYER);
  player_notes[n] = velocity != 0;
  if (velocity) note(n, velocity, FROM_PLAYER);
}

/* J. S. Bach, Prelude in C major, BWV 846. Bars 1 to 32: five notes, played as
 * 1 2 3 4 5 3 4 5, two times. Then two bars of sixteen notes, and the last chord. */
static const uint8_t bach[32][5] = {
  {60,64,67,72,76}, {60,62,69,74,77}, {59,62,67,74,77}, {60,64,67,72,76}, {60,64,69,76,81}, {60,62,66,69,74},
  {59,62,67,74,79}, {59,60,64,67,72}, {57,60,64,67,72}, {50,57,62,66,72}, {55,59,62,67,71}, {55,58,64,67,73},
  {53,57,62,69,74}, {53,56,62,65,71}, {52,55,60,67,72}, {52,53,57,60,65}, {50,53,57,60,65}, {43,50,55,59,65},
  {48,52,55,60,64}, {48,55,58,60,64}, {41,53,57,60,64}, {42,48,57,60,63}, {44,53,59,60,62}, {43,53,55,59,62},
  {43,52,55,60,64}, {43,50,55,60,65}, {43,50,55,59,65}, {43,51,57,60,66}, {43,52,55,60,67}, {43,50,55,60,65},
  {43,50,55,59,65}, {36,48,55,58,64}};
static const uint8_t bach_end[2][16] = {
  {36,48,53,57,60,65,60,57,60,57,53,57,53,50,53,50}, {36,47,67,71,74,77,74,71,74,71,67,71,62,65,64,62}};
static const uint8_t bach_last[5] = {36, 48, 64, 67, 72};
static const char bach_loud[] = "22334543223343322212233344555443321";

static void play_bach(void) {
  uint32_t step = play_at / 2, bar = step / 16;
  int i = (int)(step % 16);
  if (play_at++ & 1) {  /* between two notes: the pedal goes down again after each change */
    if (i == 0 || (i == 8 && bar >= 32)) pedal(EV_PEDAL, FROM_PLAYER, 1);
    play_next += 21;
    return;
  }
  if (bar > 34 || (bar == 34 && i > 0)) {
    if (bar == 34 && i < 15) { play_next += 21; return; }
    stop_playing();
    return;
  }
  int loud = 46 + 6 * (bach_loud[bar] - '0'), slow = bar == 33 ? i : 0;
  if (i % 4 == 0) beat_start = blocks;
  if (i == 0) pedal(EV_PEDAL, FROM_PLAYER, 0);
  if (i == 0 || (bar < 32 && i == 8))
    for (int n = LOWEST; n <= HIGHEST; n++) if (player_notes[n]) player_note(n, 0);
  if (bar == 34) {
    for (int k = 0; k < 5; k++) player_note(bach_last[k], 50 + 3 * k);
  } else if (bar >= 32) {
    if (i > 2) player_note(bach_end[bar - 32][i - 1], 0);
    player_note(bach_end[bar - 32][i], loud + (int)(blocks * 7 % 5));
  } else {
    int k = i % 8;
    if (k > 4) k -= 3;
    if (i % 8 > 2) player_note(bach[bar][i % 8 == 5 ? 4 : k - 1], 0);
    player_note(bach[bar][k], loud + (k == 4 ? 7 : k == 0 ? 4 : -3) - (i >= 8 ? 4 : 0) + (int)(blocks * 7 % 5));
  }
  play_next += (uint32_t)(16 + slow);
}

static void run_player(void) {
  if (playing == BACH) {
    if ((int32_t)(blocks - play_next) >= 0) play_bach();
    return;
  }
  while (playing == TAKE && (int32_t)(blocks - play_next) >= 0) {
    if (play_at >= take_length) { stop_playing(); return; }
    event_t e = take[play_at++];
    if (e.what >= LOWEST) player_note(e.what, e.value);
    else pedal(e.what, FROM_PLAYER, e.value);
    if (play_at < take_length) play_next += take[play_at].wait;
    else play_next += 170;
  }
}

static void start_playing(int what) {
  stop_recording();
  stop_playing();
  playing = what;
  play_at = 0;
  play_next = play_start = beat_start = blocks;
  message = 0;
}

/* ==== The keys, the buttons and the knobs ==== */

static uint8_t key_note[FM1_NOTE_KEYS];  /* the note that a pressed key plays, or 0 */
static uint32_t dice = 7;

static int note_of_key(int key) {
  int n = 53 + key + 12 * set.octave + set.transpose;
  return n < LOWEST || n > HIGHEST ? 0 : n;
}

static void read_keys(void) {
  uint32_t pressed = fm1_input_note_edges(), held = fm1_in.notes;
  for (int k = 0; k < (int)FM1_NOTE_KEYS; k++) {
    int hit = pressed >> k & 1;
    if (key_note[k] && (hit || !(held >> k & 1))) {
      note(key_note[k], 0, FROM_BUTTON);
      fm1_midi_send(FM1_MIDI_PACKET(0x80, key_note[k], 0));
      key_note[k] = 0;
    }
    if (hit && note_of_key(k)) {
      dice = dice * 1103515245u + 12345u;  /* no finger strikes twice the same */
      int v = set.knob[0] + (int)(dice >> 16) % 7 - 3;
      v = v < 1 ? 1 : v > 127 ? 127 : v;
      key_note[k] = (uint8_t)note_of_key(k);
      note(key_note[k], v, FROM_BUTTON);
      fm1_midi_send(FM1_MIDI_PACKET(0x90, key_note[k], v));
    }
  }
}

static void read_midi(void) {
  uint32_t packet;
  for (int i = 0; i < 32 && fm1_midi_take(&packet); i++) {
    int type = FM1_MIDI_STATUS(packet) & 0xF0, a = FM1_MIDI_DATA1(packet), b = FM1_MIDI_DATA2(packet);
    if (type == 0x90 || type == 0x80) note(a, type == 0x90 ? b : 0, FROM_MIDI);
    else if (type == 0xB0 && a == 64) pedal(EV_PEDAL, FROM_MIDI, b >= 64);
    else if (type == 0xB0 && a == 67) pedal(EV_SOFT, FROM_MIDI, b >= 64);
    else if (type == 0xB0 && (a == 120 || a == 123)) {
      memset(down, 0, sizeof down);
      send(EV_PANIC, 0);
    }
  }
}

/* A button as a pedal: a tap locks it or lets it go, a long press is the pedal itself. */
static void pedal_button(int button, int which, uint32_t pressed, uint32_t released, uint32_t *since) {
  int *bits = which == EV_PEDAL ? &pedal_from : &soft_from;
  if (pressed & BIT(button)) {
    int on = !(*bits & FROM_BUTTON);
    pedal(which, FROM_BUTTON, on);
    *since = on ? blocks + 1 : 0;
  }
  if ((released & BIT(button)) && *since) {
    if (blocks + 1 - *since > 70) pedal(which, FROM_BUTTON, 0);
    *since = 0;
  }
}

static int limited(int value, int low, int high) { return value < low ? low : value > high ? high : value; }

static void save(void) {
  settings_t copy = set;
  copy.events = take_length;
  int bad = fm1_store_save(0, &copy, sizeof copy);
  for (uint32_t slot = 0, at = 0; at < take_length; slot++, at += EVENTS_IN_SLOT) {
    uint32_t n = take_length - at;
    if (n > EVENTS_IN_SLOT) n = EVENTS_IN_SLOT;
    bad |= fm1_store_save(1 + slot, take + at, n * sizeof(event_t));
  }
  say(bad ? "COULD NOT SAVE" : "SAVED");
}

static void load(void) {
  settings_t s;
  set = normal;
  if (fm1_store_load(0, &s, sizeof s) != (int)sizeof s || s.magic != MAGIC) return;
  s.knob[0] = (int16_t)limited(s.knob[0], 1, 127);
  s.knob[1] = (int16_t)limited(s.knob[1], -10, 10);
  s.knob[2] = (int16_t)limited(s.knob[2], 0, 20);
  s.knob[3] = (int16_t)limited(s.knob[3], 0, 20);
  s.piano = (int16_t)limited(s.piano, 0, PIANOS - 1);
  s.tune = (int16_t)limited(s.tune, 415, 466);
  s.transpose = (int16_t)limited(s.transpose, -11, 11);
  s.octave = (int16_t)limited(s.octave, -3, 3);
  set = s;
  uint32_t want = s.events > EVENTS ? 0 : s.events;
  for (uint32_t slot = 0, at = 0; at < want; slot++, at += EVENTS_IN_SLOT) {
    uint32_t n = want - at;
    if (n > EVENTS_IN_SLOT) n = EVENTS_IN_SLOT;
    if (fm1_store_load(1 + slot, take + at, n * sizeof(event_t)) != (int)(n * sizeof(event_t))) return;
  }
  for (uint32_t i = 0; i < want; i++)
    if (take[i].what > HIGHEST || take[i].value > 127 || (take[i].what > EV_SOFT && take[i].what < LOWEST)) return;
  take_length = want;
}

static void read_controls(void) {
  static uint32_t sustain_since, soft_since;
  uint32_t released, pressed = fm1_input_edges(&released);
  if ((pressed & BIT(FM1_BTN_OCT_DOWN)) && set.octave > -3) set.octave--;
  if ((pressed & BIT(FM1_BTN_OCT_UP)) && set.octave < 3) set.octave++;
  pedal_button(FM1_BTN_ENV, EV_PEDAL, pressed, released, &sustain_since);
  pedal_button(FM1_BTN_LFO, EV_SOFT, pressed, released, &soft_since);
  if (pressed & BIT(FM1_BTN_PLAY)) {
    stop_recording();
    if (playing) stop_playing();
    else start_playing(take_length ? TAKE : BACH);
  }
  if (pressed & BIT(FM1_BTN_SEQ)) {
    if (playing == BACH) stop_playing();
    else start_playing(BACH);
  }
  if (pressed & BIT(FM1_BTN_REC)) {
    if (recording) stop_recording();
    else {
      stop_playing();
      recording = 1;
      rec_notes = 0;
      take_length = 0;
      message = 0;
      if (pedal_from) record(EV_PEDAL, 1);
      if (soft_from) record(EV_SOFT, 1);
    }
  }
  if (pressed & BIT(FM1_BTN_HOME)) {
    stop_playing();
    stop_recording();
    set = normal;
    pedal_from = soft_from = 0;
    sustain_since = soft_since = 0;
    memset(down, 0, sizeof down);
    memset(key_note, 0, sizeof key_note);
    send(EV_PANIC, 0);
    send(EV_PEDAL, 0);
    send(EV_SOFT, 0);
    say("BACK TO NORMAL");
  }
  if (pressed & BIT(FM1_BTN_SAVE)) save();

  static const int16_t low[4] = {1, -10, 0, 0}, high[4] = {127, 10, 20, 20};
  for (int i = 0; i < 4; i++) {
    int32_t clicks = fm1_enc_take(FM1_ENC_KNOB1 + (uint32_t)i);
    if (clicks) set.knob[i] = (int16_t)limited(set.knob[i] + clicks * (i == 0 ? 3 : 1), low[i], high[i]);
  }
  int32_t clicks = fm1_enc_take(FM1_ENC_PRESETS);
  if (clicks) set.piano = (int16_t)(((set.piano + clicks) % PIANOS + PIANOS) % PIANOS);
  clicks = fm1_enc_take(FM1_ENC_SELECT);
  if (clicks) set.transpose = (int16_t)limited(set.transpose + clicks, -11, 11);
  clicks = fm1_enc_take(FM1_ENC_ALGORITHM);
  if (clicks) set.tune = (int16_t)limited(set.tune + clicks, 415, 466);
}

/* ==== LEDs ==== */

static void led(int id, int level) {
  static uint8_t shown[FM1_NLED];  /* all are off at the start */
  if (shown[id] == level) return;
  shown[id] = (uint8_t)level;
  fm1_led_level((uint32_t)id, level);
}

static void show_leds(void) {
  int blink = blocks / 43 & 1 ? FM1_LED_ON : FM1_LED_OFF;
  int beat = blink;
  if (playing == BACH) beat = blocks - beat_start < 60 ? FM1_LED_ON : FM1_LED_OFF;
  led(FM1_BTN_OCT_DOWN, set.octave > -3 ? FM1_LED_ON : FM1_LED_OFF);
  led(FM1_BTN_OCT_UP, set.octave < 3 ? FM1_LED_ON : FM1_LED_OFF);
  led(FM1_BTN_ENV, pedal_from & ~FROM_PLAYER ? blink : FM1_LED_ON);
  led(FM1_BTN_LFO, soft_from & ~FROM_PLAYER ? blink : FM1_LED_ON);
  led(FM1_BTN_HOME, FM1_LED_ON);
  led(FM1_BTN_SAVE, FM1_LED_ON);
  led(FM1_BTN_SEQ, playing == BACH ? beat : FM1_LED_ON);
  led(FM1_BTN_PLAY, playing ? beat : FM1_LED_ON);
  led(FM1_LED_PLAY_RED, recording ? FM1_LED_ON : FM1_LED_OFF);
  led(FM1_BTN_REC, recording ? blink : FM1_LED_ON);
  for (int k = 0; k < (int)FM1_NOTE_KEYS; k++) {
    int n = note_of_key(k), level = FM1_LED_OFF;
    if (key_note[k] || (n && down[n])) level = FM1_LED_ON;
    else if (n && note_level[n] > 0.012f) level = FM1_LED_MID;
    else if (n && note_level[n] > 0.0015f) level = FM1_LED_GLOW;
    led((int)FM1_KEY_NOTE0 + k, level);
  }
}

/* ==== Screen ==== */

#define RGB(r, g, b) ((uint16_t)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | (b) >> 3))
#define LACQUER RGB(12, 10, 12)
#define IVORY RGB(244, 236, 216)
#define GOLD RGB(240, 184, 72)
#define BRONZE RGB(120, 88, 40)
#define GREY RGB(150, 142, 134)
#define FELT RGB(168, 24, 32)

/* 5 x 7 pixels, from space to Z: five columns each, the low bit on top. */
static const uint8_t font[59][5] = {
  {0,0,0,0,0}, {0,0,95,0,0}, {0,7,0,7,0}, {20,127,20,127,20}, {36,42,127,42,18}, {35,19,8,100,98},
  {54,73,85,34,80}, {0,5,3,0,0}, {0,28,34,65,0}, {0,65,34,28,0}, {20,8,62,8,20}, {8,8,62,8,8},
  {0,80,48,0,0}, {8,8,8,8,8}, {0,96,96,0,0}, {32,16,8,4,2}, {62,81,73,69,62}, {0,66,127,64,0},
  {66,97,81,73,70}, {33,65,69,75,49}, {24,20,18,127,16}, {39,69,69,69,57}, {60,74,73,73,48}, {1,113,9,5,3},
  {54,73,73,73,54}, {6,73,73,41,30}, {0,54,54,0,0}, {0,86,54,0,0}, {8,20,34,65,0}, {20,20,20,20,20},
  {0,65,34,20,8}, {2,1,81,9,6}, {50,73,121,65,62}, {126,17,17,17,126}, {127,73,73,73,54}, {62,65,65,65,34},
  {127,65,65,34,28}, {127,73,73,73,65}, {127,9,9,9,1}, {62,65,73,73,122}, {127,8,8,8,127}, {0,65,127,65,0},
  {32,64,65,63,1}, {127,8,20,34,65}, {127,64,64,64,64}, {127,2,12,2,127}, {127,4,8,16,127}, {62,65,65,65,62},
  {127,9,9,9,6}, {62,65,81,33,94}, {127,9,25,41,70}, {70,73,73,73,49}, {1,1,127,1,1}, {63,64,64,64,63},
  {31,32,64,32,31}, {63,64,56,64,63}, {99,20,8,20,99}, {7,8,112,8,7}, {97,81,73,69,67},
};

static uint16_t pixels[240 * 16];

/* Writes `text` in a field of `width` characters. */
static void write_text(int x, int y, const char *text, int width, int size, uint16_t ink, uint16_t paper) {
  int w = width * 6 * size, h = 8 * size, ended = 0;
  for (int i = 0; i < width; i++) {
    if (!ended && !text[i]) ended = 1;
    int c = ended ? ' ' : text[i];
    if (c < ' ' || c > 'Z') c = ' ';
    for (int px = 0; px < 6 * size; px++) {
      int bits = px / size < 5 ? font[c - ' '][px / size] : 0;
      for (int py = 0; py < h; py++)
        pixels[py * w + i * 6 * size + px] = bits >> (py / size) & 1 ? ink : paper;
    }
  }
  fm1_lcd_blit((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, pixels, (uint32_t)(w * h));
}

static void fill(int x, int y, int w, int h, uint16_t colour) {
  fm1_lcd_fill_rect((uint32_t)x, (uint32_t)y, (uint32_t)w, (uint32_t)h, colour);
}

static char *put_text(char *to, const char *from) {
  while (*from) *to++ = *from++;
  *to = 0;
  return to;
}
static char *put_number(char *to, int n, int sign) {
  if (n < 0) *to++ = '-';
  else if (sign) *to++ = '+';
  if (n < 0) n = -n;
  if (n > 99) *to++ = (char)('0' + n / 100);
  if (n > 9) *to++ = (char)('0' + n / 10 % 10);
  *to++ = (char)('0' + n % 10);
  *to = 0;
  return to;
}

/* Draws a text line only when it is not on the screen yet. */
typedef struct { char text[40]; uint16_t ink; } line_t;
static void write_line(line_t *shown, int x, int y, const char *text, int width, int size, uint16_t ink) {
  int same = shown->ink == ink;
  for (int i = 0; same; i++) {
    if (shown->text[i] != text[i]) same = 0;
    if (!text[i]) break;
  }
  if (same) return;
  put_text(shown->text, text);
  shown->ink = ink;
  write_text(x, y, text, width, size, ink, LACQUER);
}

static int is_black(int n) { return 0x54A >> (n % 12) & 1; }  /* C sharp, D sharp, F sharp, ... */

/* The strings, seen from above: long in the bass and short in the treble. */
#define HARP_Y 38
#define HARP_H 86
static int string_x(int s) { return 1 + s * 27 / 10; }
static int string_length(int s) {
  float t = 1.0f - (float)s / 87.0f;
  return 14 + (int)(34.0f * t + 30.0f * t * t * (3.0f - 2.0f * t) * t);
}

static void draw_string(int s, int glow) {  /* glow: 0 to 7 */
  int x = string_x(s), w = string_x(s + 1) - x, top = HARP_H - string_length(s);
  uint16_t wire = RGB(150 + 15 * glow, 104 + 20 * glow, 50 + 22 * glow);
  uint16_t wood = RGB(62 + 22 * glow, 30 + 16 * glow, 14 + 5 * glow);
  for (int y = 0; y < HARP_H; y++) {
    int body = y - top;
    for (int i = 0; i < w; i++) {
      uint16_t c = LACQUER;
      if (body >= 0) c = i == 0 ? wire : wood;
      if (body < 0 && body >= -3) c = GOLD;
      if (body == 9 || body == 10) c = RGB(34, 16, 10);  /* the bridge */
      pixels[y * w + i] = c;
    }
  }
  fm1_lcd_blit((uint32_t)x, HARP_Y, (uint32_t)w, HARP_H, pixels, (uint32_t)(w * HARP_H));
}

/* All 88 keys, very small, below their strings. */
#define SMALL_Y 128
static void draw_small_key(int s, int lit) {
  int x = string_x(s), w = string_x(s + 1) - x, n = s + LOWEST;
  fill(x, SMALL_Y, w, 9, lit ? GOLD : is_black(n) ? RGB(40, 36, 36) : IVORY);
}

/* The 27 keys of the FM-1. States: 0 up, 1 ringing, 2 down, 3 has no note. */
#define KEYS_Y 144
#define KEYS_H 50
#define BLACK_H 31
#define WHITE_W 15
static uint8_t key_state[FM1_NOTE_KEYS];
static int name_c[16];  /* the octave of a white key that is a C, or -1 */

static int white_place(int key) {  /* white keys to the left of this key; key 0 is F */
  static const uint8_t place[12] = {0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6};
  return key / 12 * 7 + place[key % 12];
}
static int black_key(int key) { return 0x54A >> ((key + 5) % 12) & 1; }

static uint16_t key_colour(int px, int py) {
  int white = px / WHITE_W, key = -1;
  for (int k = 0; k < (int)FM1_NOTE_KEYS; k++) {
    int at = white_place(k);
    if (black_key(k)) {
      int from = at * WHITE_W - 5;
      if (px >= from && px < from + 9 && py < BLACK_H) {
        int state = key_state[k], edge = px == from || px == from + 8 || py >= BLACK_H - 2;
        if (state == 2) return edge ? BRONZE : GOLD;
        if (state == 1) return edge ? RGB(30, 26, 26) : RGB(136, 100, 48);
        if (state == 3) return RGB(20, 18, 20);
        return edge || py > BLACK_H - 6 ? RGB(18, 16, 18) : RGB(52, 48, 50);
      }
    } else if (at == white) {
      key = k;
    }
  }
  int state = key < 0 ? 3 : key_state[key], in = px % WHITE_W;
  if (in == WHITE_W - 1 || py == 0) return LACQUER;
  if (state == 3) return RGB(58, 54, 52);
  if (state == 2) return py > KEYS_H - 3 ? BRONZE : GOLD;
  if (py > KEYS_H - 4) return RGB(176, 164, 144);
  return state == 1 ? RGB(248, 216, 144) : IVORY;
}

static void draw_key(int key) {
  int at = white_place(key), black = black_key(key);
  int x = at * WHITE_W - (black ? 5 : 0), w = black ? 9 : WHITE_W, h = black ? BLACK_H : KEYS_H;
  for (int y = 0; y < h; y++)
    for (int i = 0; i < w; i++) pixels[y * w + i] = key_colour(x + i, y);
  int octave = black ? -1 : name_c[at];
  if (octave >= 0)
    for (int i = 0; i < 11; i++)
      for (int y = 0; y < 7; y++)
        if (i != 5 && font[(i < 5 ? 'C' : '0' + octave) - ' '][i < 5 ? i : i - 6] >> y & 1)
          pixels[(y + 37) * w + 1 + i] = RGB(90, 76, 64);
  fm1_lcd_blit((uint32_t)x, KEYS_Y, (uint32_t)w, (uint32_t)h, pixels, (uint32_t)(w * h));
}

static void draw_battery(int level) {
  if (level == FM1_BATTERY_USB) { write_text(218, 7, "USB", 3, 1, GREY, LACQUER); return; }
  fill(216, 5, 22, 12, LACQUER);
  if (level < 0) return;
  uint16_t c = level ? GREY : RGB(224, 56, 40);
  fill(216, 6, 20, 10, c);
  fill(236, 9, 2, 4, c);
  fill(217, 7, 18, 8, LACQUER);
  for (int i = 0; i < level; i++) fill(219 + 5 * i, 9, 4, 4, c);
}

static void draw_chip(int x, const char *text, int width, int on) {
  uint16_t paper = on ? GOLD : RGB(44, 38, 38);
  fill(x, 199, width * 6 + 5, 11, paper);
  write_text(x + 3, 201, text, width, 1, on ? LACQUER : IVORY, paper);
}

static char *put_time(char *to, uint32_t block_count) {
  int seconds = (int)(block_count / 172);
  to = put_number(to, seconds / 60, 0);
  *to++ = ':';
  *to++ = (char)('0' + seconds % 60 / 10);
  return put_number(to, seconds % 10, 0);
}

/* Draws what changed, and only a part of it in one call. */
static void draw(void) {
  static line_t title, status, place, knob[4];
  static uint8_t glow_shown[88], small_shown[88];
  static int chips = -1, battery = -2, range = -999, values[4] = {-99, -99, -99, -99}, turn;
  char text[40], *end;

  if (range != set.octave * 12 + set.transpose) {
    range = set.octave * 12 + set.transpose;
    int first = 53 + range - LOWEST, last = first + 26;
    if (first < 0) first = 0;
    if (last > 87) last = 87;
    fill(0, 139, 240, 3, LACQUER);
    fill(string_x(first), 139, string_x(last + 1) - string_x(first), 3, GOLD);
    for (int k = 0; k < (int)FM1_NOTE_KEYS; k++) {
      if (black_key(k)) continue;
      int n = note_of_key(k);
      name_c[white_place(k)] = n && n % 12 == 0 ? n / 12 - 1 : -1;
      key_state[k] = 255;  /* draw it again */
    }
  }

  int left = 5;  /* keys to draw in this call */
  for (int k = 0; k < (int)FM1_NOTE_KEYS && left; k++) {
    int n = note_of_key(k), state = !n ? 3 : down[n] || key_note[k] ? 2 : note_level[n] > 0.004f ? 1 : 0;
    if (key_state[k] == state) continue;
    key_state[k] = (uint8_t)state;
    draw_key(k);
    left--;
  }

  left = 7;  /* strings to draw */
  for (int i = 0; i < 88 && left; i++) {
    turn = turn == 87 ? 0 : turn + 1;
    float level = note_level[turn + LOWEST];
    int glow = 0;
    for (float step = 0.0006f; glow < 7 && level > step; step *= 2.6f) glow++;
    if (glow != glow_shown[turn]) {
      glow_shown[turn] = (uint8_t)glow;
      draw_string(turn, glow);
      left--;
    }
    int lit = down[turn + LOWEST] != 0;
    if (lit != small_shown[turn]) {
      small_shown[turn] = (uint8_t)lit;
      draw_small_key(turn, lit);
    }
  }

  write_line(&title, 4, 4, pianos[set.piano].name, 16, 2, IVORY);
  if (message && (int32_t)(message_until - blocks) < 0) message = 0;
  if (message) put_text(text, message);
  else if (recording && !rec_notes) put_text(text, "REC: PLAY A NOTE");
  else if (recording) put_time(put_text(text, "REC "), blocks - rec_start);
  else if (playing == BACH) put_text(text, "BACH: PRELUDE IN C");
  else if (playing) put_time(put_text(text, "PLAY "), blocks - play_start);
  else put_text(text, take_length ? "READY. PLAY: TAKE" : "READY. PLAY: BACH");
  write_line(&status, 4, 26, text, 22, 1, recording ? RGB(255, 80, 64) : playing || message ? GOLD : GREY);
  end = put_number(put_text(text, "OCT"), set.octave, 1);
  end = put_number(put_text(end, " KEY"), set.transpose, 1);
  put_number(put_text(end, " A"), set.tune, 0);
  write_line(&place, 240 - 6 * 17, 26, text, 17, 1, GREY);

  int now = (pedal_from != 0) | (soft_from != 0) << 1 | (playing == BACH) << 2;
  if (now != chips) {
    int changed = chips < 0 ? 7 : now ^ chips;
    chips = now;
    if (changed & 1) draw_chip(4, "ENV SUSTAIN", 11, now & 1);
    if (changed & 2) draw_chip(82, "LFO SOFT", 8, now & 2);
    if (changed & 4) draw_chip(142, "SEQ BACH", 8, now & 4);
  }

  static const char *const names[4] = {"TOUCH ", "TONE ", "ROOM ", "RESON "};
  for (int i = 0; i < 4; i++) {
    int v = set.knob[i];
    if (v == values[i]) continue;
    values[i] = v;
    put_number(put_text(text, names[i]), v, i == 1);
    write_line(&knob[i], 4 + 60 * i, 217, text, 9, 1, IVORY);
    int x = 4 + 60 * i, size = i == 0 ? v * 52 / 127 : i == 1 ? 0 : v * 52 / 20;
    fill(x, 228, 52, 6, RGB(44, 38, 38));
    if (i == 1) {
      int from = v < 0 ? 26 + v * 26 / 10 : 26, wide = (v < 0 ? -v : v) * 26 / 10;
      fill(x + from, 228, wide, 6, GOLD);
      fill(x + 25, 226, 2, 10, GREY);
    } else {
      fill(x, 228, size, 6, GOLD);
    }
  }

  int b = fm1_battery();
  if (b != battery) { battery = b; draw_battery(b); }
}

/* ==== The program ==== */

void setup(void) {
  load();
  setup_sound();
  fill(0, 0, 240, 240, LACQUER);
  fill(0, 124, 240, 3, FELT);
  for (int s = 0; s < 88; s++) {
    draw_string(s, 0);
    draw_small_key(s, 0);
  }
  memset(key_state, 255, sizeof key_state);
}

void loop(void) {
  read_controls();
  read_keys();
  read_midi();
  run_player();
  show_leds();
  draw();
}
