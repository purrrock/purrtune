/**
  ******************************************************************************
  * @file    composer.c
  * @brief   Rule-based melody generator
  *
  *          A composition has four parts of four bars: A A B A.
  *          In every part bar 1 and 3 share a motif, bar 4 is a cadence.
  *          Pitches are indexes of the scale: 0 = A3, 7 = A4, 14 = A5.
  ******************************************************************************
  */
#include "composer.h"
#include "rhythm.h"

#define ARRAY_SIZE(a)  (sizeof(a) / sizeof((a)[0]))

#define TOP_NOTE    14
#define MAX_LEAP    4      /* scale steps between neighbouring notes */
#define CLASS_F     5
#define CLASS_GS    6
#define ANCHOR_A    7      /* A4 */
#define ANCHOR_B    11     /* E5: part B sits higher */

enum { CH_AM, CH_F, CH_DM, CH_E };

static const uint16_t scale_hz[TOP_NOTE + 1] =
{
  220, 247, 262, 294, 330, 349, 415,
  440, 494, 523, 587, 659, 698, 831,
  880
};

/* Bit n = scale class n (A B C D E F G#) belongs to the chord */
static const uint8_t chord_mask[] =
{
  (1U << 0) | (1U << 2) | (1U << 4),  /* Am: A C E  */
  (1U << 5) | (1U << 0) | (1U << 2),  /* F:  F A C  */
  (1U << 3) | (1U << 5) | (1U << 0),  /* Dm: D F A  */
  (1U << 4) | (1U << 6) | (1U << 1),  /* E:  E G# B */
};

static const uint8_t progressions_a[][4] =
{
  {CH_AM, CH_F,  CH_DM, CH_E},
  {CH_AM, CH_DM, CH_E,  CH_AM},
  {CH_AM, CH_F,  CH_E,  CH_AM},
};

static const uint8_t progressions_b[][4] =
{
  {CH_DM, CH_AM, CH_DM, CH_E},
  {CH_F,  CH_DM, CH_F,  CH_E},
  {CH_AM, CH_E,  CH_AM, CH_E},
};

/* Half-bar rhythm cells, 8 steps each. Negative = rest, 0 = end. */
static const int8_t cells_a[][4] =  /* ordered from sparse to dense */
{
  {4, 4}, {2, 2, 4}, {4, 2, 2}, {3, 3, 2}, {2, 2, 2, -2}, {2, 2, 2, 2},
};
#define DENSITY_LEVELS  3U  /* each level picks from 4 neighbouring cells */
#define DENSITY_CELLS   4U

static const int8_t cells_b[][4] =
{
  {4, 4}, {8}, {6, 2}, {4, 2, 2}, {4, -2, 2},
};

static const int8_t cell_half_end[4] = {6, -2};   /* ends on E: take a breath */
static const int8_t cell_pickup[4]   = {6, 1, 1};  /* short run into the next part */

/* Melodic movement in scale steps: runs, zigzags and arches */
static const int8_t contours[][8] =
{
  { 1,  1,  1,  1,  1,  1,  1,  1},
  {-1, -1, -1, -1, -1, -1, -1, -1},
  { 2, -1,  2, -1,  2, -1,  2, -1},
  { 1, -1,  2, -2,  1, -1,  2, -2},
  { 2,  2, -1, -1, -2,  1,  1, -1},
  {-2,  1, -2,  1,  2,  1, -1, -1},
};

typedef struct
{
  uint8_t cell[2];
  uint8_t contour;
  uint8_t staccato;
} Motif;

static uint32_t rng;
static Motif motif_a[2];
static Motif motif_b[2];
static uint8_t variation[2];     /* replacement cells for repeats of A */
static uint8_t prog_a;
static uint8_t prog_b;
static uint8_t long_ending;
static uint8_t meow;
static uint8_t part;             /* 0..3 = A A B A */
static uint8_t bar;              /* 0..3 */
static uint8_t tail;             /* 1, 2: long ending, 3: meow */
static int8_t last;              /* previous note */

/* xorshift32 */
static uint32_t Random(uint32_t n)
{
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng % n;
}

static uint16_t NoteHz(int32_t note)
{
  uint32_t hz = (note > TOP_NOTE) ? 2U * scale_hz[note - 7] : scale_hz[note];

  return (uint16_t)(hz << COMPOSER_OCTAVE_SHIFT);
}

/* Returns the new event, or NULL if the bar buffer is full */
static Music_Event *AddEvent(Music_Event *events, uint8_t *count, int8_t note,
                             uint8_t steps, uint8_t flags)
{
  if (*count >= COMPOSER_MAX_EVENTS)
  {
    return NULL;
  }

  Music_Event *event = &events[(*count)++];

  event->frequency = 0U;  /* rest */
  if (note >= 0)
  {
    event->frequency = NoteHz(note);
    last = note;
  }
  event->arpeggio[0] = 0U;
  event->arpeggio[1] = 0U;
  event->steps = steps;
  event->flags = flags;
  return event;
}

/* Turn a long note into a fast arpeggio over the chord tones above it */
static void MakeArpeggio(Music_Event *event, int8_t note, uint8_t chord)
{
  uint8_t found = 0U;

  if (event == NULL)
  {
    return;
  }
  for (int32_t n = note + 1; (n < note + 7) && (found < 2U); n++)
  {
    if ((chord_mask[chord] & (1U << (n % 7))) != 0U)
    {
      event->arpeggio[found++] = NoteHz(n);
    }
  }
  if (found == 2U)
  {
    event->flags |= MUSIC_ARPEGGIO;
  }
}

static uint8_t Allowed(int32_t note, uint8_t chord, uint8_t strong, uint8_t aug_ok)
{
  if ((note < 0) || (note > TOP_NOTE) ||
      (note - last > MAX_LEAP) || (last - note > MAX_LEAP))
  {
    return 0U;
  }

  uint8_t from = (uint8_t)(last % 7);
  uint8_t to = (uint8_t)(note % 7);

  if (strong && ((chord_mask[chord] & (1U << to)) == 0U))
  {
    return 0U;
  }
  /* G# resolves up to A, unless the chord of a strong beat has no A */
  if ((from == CLASS_GS) && (!strong || (chord_mask[chord] & 1U)) &&
      (note != last + 1))
  {
    return 0U;
  }
  /* The augmented second F - G# is a rare colour */
  if (!aug_ok && (((from == CLASS_F) && (to == CLASS_GS)) ||
                  ((from == CLASS_GS) && (to == CLASS_F))))
  {
    return 0U;
  }
  return 1U;
}

/* The allowed note closest to the target */
static int8_t PickNote(int32_t target, uint8_t chord, uint8_t strong)
{
  uint8_t aug_ok = (Random(8U) == 0U);

  for (int32_t d = 0; d <= TOP_NOTE; d++)
  {
    if (Allowed(target + d, chord, strong, aug_ok))
    {
      return (int8_t)(target + d);
    }
    if (Allowed(target - d, chord, strong, aug_ok))
    {
      return (int8_t)(target - d);
    }
  }
  return last;
}

/* Half a bar of melody. anchor >= 0 sets the target of the first note. */
static void AddCell(Music_Event *events, uint8_t *count, const int8_t *cell,
                    uint8_t position, uint8_t chord, const int8_t *contour,
                    uint8_t *note_number, int8_t anchor, uint8_t staccato)
{
  for (uint8_t i = 0U; (i < 4U) && (cell[i] != 0); i++)
  {
    if (cell[i] < 0)
    {
      AddEvent(events, count, -1, (uint8_t)(-cell[i]), 0U);
      position += (uint8_t)(-cell[i]);
      continue;
    }

    int8_t move = contour[*note_number % 8U];
    int32_t target = ((i == 0U) && (anchor >= 0)) ? anchor : last + move;

    if ((target < 0) || (target > TOP_NOTE))
    {
      target = last - move;  /* turn back at the edge of the range */
    }

    /* The second note of 3+3+2 is a syncopated accent */
    uint8_t flags = ((cell[0] == 3) && (i == 1U)) ? MUSIC_ACCENT : 0U;

    if (staccato && (cell[i] <= 2))
    {
      flags |= MUSIC_STACCATO;
    }

    int8_t note = PickNote(target, chord, Rhythm_IsStrongBeat(position));
    Music_Event *event = AddEvent(events, count, note, (uint8_t)cell[i], flags);

    /* Half of the very long notes become arpeggios, the rest get vibrato */
    if ((cell[i] >= 8) && (Random(2U) == 0U))
    {
      MakeArpeggio(event, note, chord);
    }
    position += (uint8_t)cell[i];
    (*note_number)++;
  }
}

static Motif RandomMotif(uint32_t cell_count)
{
  Motif motif;

  motif.cell[0] = (uint8_t)Random(cell_count);
  motif.cell[1] = (uint8_t)Random(cell_count);
  motif.contour = (uint8_t)Random(ARRAY_SIZE(contours));
  motif.staccato = (Random(3U) == 0U);
  return motif;
}

static void NewComposition(void)
{
  uint32_t density = Random(DENSITY_LEVELS);

  for (uint8_t i = 0U; i < 2U; i++)
  {
    motif_a[i] = RandomMotif(DENSITY_CELLS);
    motif_a[i].cell[0] += (uint8_t)density;
    motif_a[i].cell[1] += (uint8_t)density;
    motif_b[i] = RandomMotif(ARRAY_SIZE(cells_b));
    variation[i] = (uint8_t)(density + Random(DENSITY_CELLS));
  }
  prog_a = (uint8_t)Random(ARRAY_SIZE(progressions_a));
  prog_b = (uint8_t)Random(ARRAY_SIZE(progressions_b));
  long_ending = (Random(3U) == 0U);
  meow = (Random(4U) == 0U);
}

void Composer_Init(uint32_t seed)
{
  rng = (seed != 0U) ? seed : 1U;  /* xorshift must not start from 0 */
  part = 0U;
  bar = 0U;
  tail = 0U;
  last = ANCHOR_A;
}

uint8_t Composer_NextBar(Music_Event *events)
{
  uint8_t count = 0U;

  /* Long ending: a whole bar of E, then a whole bar of A */
  if (tail == 1U)
  {
    AddEvent(events, &count, 8, 4U, 0U);   /* B4  */
    AddEvent(events, &count, 6, 4U, 0U);   /* G#4 */
    AddEvent(events, &count, 4, 4U, 0U);   /* E4  */
    AddEvent(events, &count, 6, 4U, 0U);   /* G#4 */
    tail = 2U;
    return count;
  }
  if (tail == 2U)
  {
    MakeArpeggio(AddEvent(events, &count, ANCHOR_A, 16U, 0U), ANCHOR_A, CH_AM);
    tail = meow ? 3U : 0U;
    return count;
  }
  if (tail == 3U)
  {
    /* A rare "meow" between compositions */
    AddEvent(events, &count, -1, 4U, 0U);
    AddEvent(events, &count, ANCHOR_A, 8U, MUSIC_MEOW | MUSIC_ACCENT);
    AddEvent(events, &count, -1, 4U, 0U);
    tail = 0U;
    return count;
  }

  if ((part == 0U) && (bar == 0U))
  {
    NewComposition();
  }

  uint8_t is_b = (part == 2U);
  uint8_t is_final = (part == 3U);
  uint8_t chord = is_b ? progressions_b[prog_b][bar] : progressions_a[prog_a][bar];

  if (is_final && (bar >= 2U))
  {
    chord = (bar == 2U) ? CH_E : CH_AM;  /* V - i */
  }

  if (is_final && (bar == 3U))
  {
    /* E - G# - A into the closest tonic; after G# just hold the A */
    int8_t tonic = (last >= 11) ? TOP_NOTE : ANCHOR_A;

    if ((last % 7) != CLASS_GS)
    {
      AddEvent(events, &count, (int8_t)(tonic - 3), 4U, 0U);
      AddEvent(events, &count, (int8_t)(tonic - 1), 4U, 0U);
      AddEvent(events, &count, tonic, 8U, 0U);
    }
    else
    {
      AddEvent(events, &count, (int8_t)(last + 1), 16U, 0U);
    }
  }
  else
  {
    /* Bars 1 and 3 use motif 0, bars 2 and 4 use motif 1 */
    const Motif *motif = is_b ? &motif_b[bar % 2U] : &motif_a[bar % 2U];
    const int8_t (*cells)[4] = is_b ? cells_b : cells_a;
    const int8_t *first = cells[motif->cell[0]];
    const int8_t *second = cells[motif->cell[1]];
    const int8_t *contour = contours[motif->contour];
    int8_t anchor = ((bar % 2U) == 0U) ? (is_b ? ANCHOR_B : ANCHOR_A) : -1;
    uint8_t note_number = 0U;

    /* Small changes when A comes back */
    if ((part == 1U) && (bar == 1U))
    {
      second = cells_a[variation[0]];
    }
    if (is_final && (bar == 2U))
    {
      second = cells_a[variation[1]];
    }

    if (bar == 3U)
    {
      /* replaced below if the chord is Am */
      second = (Random(2U) == 0U) ? cell_pickup : cell_half_end;
    }

    AddCell(events, &count, first, 0U, chord, contour, &note_number, anchor,
            motif->staccato);

    /* Slide into part B and into the last return of A */
    if ((bar == 0U) && (part >= 2U) && (events[0].frequency != 0U))
    {
      events[0].flags |= MUSIC_GLIDE;
    }

    if ((bar == 3U) && (chord == CH_AM))
    {
      /* A part that ends on Am comes to rest on the nearest A */
      AddEvent(events, &count, PickNote((last >= 11) ? TOP_NOTE : ANCHOR_A,
                                        chord, 1U), 8U, 0U);
    }
    else
    {
      AddCell(events, &count, second, 8U, chord, contour, &note_number, -1,
              motif->staccato);
    }
  }

  bar++;
  if (bar == 4U)
  {
    bar = 0U;
    part++;
    if (part == 4U)
    {
      part = 0U;
      tail = long_ending ? 1U : (meow ? 3U : 0U);
    }
  }
  return count;
}
