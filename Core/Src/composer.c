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
static const int8_t cells_a[][4] =
{
  {2, 2, 2, 2}, {4, 2, 2}, {2, 2, 4}, {4, 4}, {3, 3, 2}, {2, 2, 2, -2},
};

static const int8_t cells_b[][4] =
{
  {4, 4}, {8}, {6, 2}, {4, 2, 2}, {4, -2, 2},
};

static const int8_t cell_half_end[4] = {6, -2};  /* ends on E: take a breath */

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
} Motif;

static uint32_t rng;
static Motif motif_a[2];
static Motif motif_b[2];
static uint8_t variation[2];     /* replacement cells for repeats of A */
static uint8_t prog_a;
static uint8_t prog_b;
static uint8_t long_ending;
static uint8_t part;             /* 0..3 = A A B A */
static uint8_t bar;              /* 0..3 */
static uint8_t tail;             /* 1, 2: bars of the long ending */
static int8_t last;              /* previous note */

/* xorshift32 */
static uint32_t Random(uint32_t n)
{
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng % n;
}

static void AddEvent(Music_Event *events, uint8_t *count, int8_t note,
                     uint8_t steps, uint8_t flags)
{
  Music_Event *event = &events[(*count)++];

  if (note >= 0)
  {
    event->frequency = (uint16_t)(scale_hz[note] << COMPOSER_OCTAVE_SHIFT);
    last = note;
  }
  else
  {
    event->frequency = 0U;  /* rest */
  }
  event->steps = steps;
  event->flags = flags;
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
                    uint8_t *note_number, int8_t anchor)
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

    AddEvent(events, count,
             PickNote(target, chord, Rhythm_IsStrongBeat(position)),
             (uint8_t)cell[i], flags);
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
  return motif;
}

static void NewComposition(void)
{
  for (uint8_t i = 0U; i < 2U; i++)
  {
    motif_a[i] = RandomMotif(ARRAY_SIZE(cells_a));
    motif_b[i] = RandomMotif(ARRAY_SIZE(cells_b));
    variation[i] = (uint8_t)Random(ARRAY_SIZE(cells_a));
  }
  prog_a = (uint8_t)Random(ARRAY_SIZE(progressions_a));
  prog_b = (uint8_t)Random(ARRAY_SIZE(progressions_b));
  long_ending = (Random(3U) == 0U);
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
    AddEvent(events, &count, ANCHOR_A, 16U, 0U);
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
      second = cell_half_end;  /* replaced below if the chord is Am */
    }

    AddCell(events, &count, first, 0U, chord, contour, &note_number, anchor);

    if ((bar == 3U) && (chord == CH_AM))
    {
      /* A part that ends on Am comes to rest on the nearest A */
      AddEvent(events, &count, PickNote((last >= 11) ? TOP_NOTE : ANCHOR_A,
                                        chord, 1U), 8U, 0U);
    }
    else
    {
      AddCell(events, &count, second, 8U, chord, contour, &note_number, -1);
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
      tail = long_ending ? 1U : 0U;
    }
  }
  return count;
}
