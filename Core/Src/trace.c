/**
  ******************************************************************************
  * @file    trace.c
  * @brief   Text log of what is playing, sent to USART2
  ******************************************************************************
  */
#include "trace.h"

#if TRACE_ENABLED

#include "usart.h"

#define RING_SIZE   1024U  /* power of two */
#define LINE_SIZE   96U

static uint8_t ring[RING_SIZE];
static uint16_t head;      /* next free byte */
static uint16_t tail;      /* next byte to send */
static uint16_t dropped;   /* lines lost because the ring was full */

static char line[LINE_SIZE];
static uint8_t length;

/* Scale of the composer: A harmonic minor, A3-A5 (see composer.c) */
static const struct { uint16_t hz; const char *name; } notes[] =
{
  {220, "A3"}, {247, "B3"}, {262, "C4"}, {294, "D4"}, {330, "E4"}, {349, "F4"},
  {415, "G#4"}, {440, "A4"}, {494, "B4"}, {523, "C5"}, {587, "D5"}, {659, "E5"},
  {698, "F5"}, {831, "G#5"}, {880, "A5"}
};

static void Put(const char *text)
{
  while ((*text != '\0') && (length < LINE_SIZE - 2U))
  {
    line[length++] = *text++;
  }
}

static void PutChar(char c)
{
  if (length < LINE_SIZE - 2U)
  {
    line[length++] = c;
  }
}

/* Number with leading characters up to the given width */
static void PutNum(uint32_t value, uint8_t width, char fill)
{
  char digits[10];
  uint8_t count = 0U;

  do
  {
    digits[count++] = (char)('0' + (value % 10U));
    value /= 10U;
  } while ((value != 0U) && (count < sizeof(digits)));

  for (uint8_t i = count; i < width; i++)
  {
    PutChar(fill);
  }
  while (count > 0U)
  {
    PutChar(digits[--count]);
  }
}

static void PutPadded(const char *text, uint8_t width)
{
  uint8_t before = length;

  Put(text);
  while ((uint8_t)(length - before) < width)
  {
    PutChar(' ');
  }
}

static void Send(const char *text, uint8_t count)
{
  for (uint8_t i = 0U; i < count; i++)
  {
    ring[head] = (uint8_t)text[i];
    head = (uint16_t)((head + 1U) & (RING_SIZE - 1U));
  }
}

static uint16_t Free(void)
{
  return (uint16_t)((tail - head - 1U) & (RING_SIZE - 1U));
}

/* Finish the line and put it into the ring, or drop it if there is no room */
static void EndLine(void)
{
  line[length++] = '\r';
  line[length++] = '\n';

  if (Free() >= (uint16_t)(length + 24U))
  {
    if (dropped != 0U)
    {
      static const char note[] = "(some lines were lost)\r\n";

      Send(note, (uint8_t)(sizeof(note) - 1U));
      dropped = 0U;
    }
    Send(line, length);
  }
  else if (dropped < 0xFFFFU)
  {
    dropped++;
  }
  length = 0U;
}

static void PutTime(uint32_t ms)
{
  PutNum(ms / 1000U, 5U, ' ');
  PutChar('.');
  PutNum(ms % 1000U, 3U, '0');
}

void Trace_Start(uint32_t seed)
{
  const char *hex = "0123456789ABCDEF";

  Put("PurrTune, seed 0x");
  for (int8_t shift = 28; shift >= 0; shift -= 4)
  {
    PutChar(hex[(seed >> (uint8_t)shift) & 0xFU]);
  }
  EndLine();
}

void Trace_Bar(const Composer_Info *info)
{
  if (info->new_composition)
  {
    Put("=== New composition: ");
    PutNum(10000U / info->tempo_pct, 0U, ' ');
    Put(" BPM, density ");
    PutNum(info->density, 0U, ' ');
    Put(", progression A");
    PutNum(info->prog_a, 0U, ' ');
    Put(" B");
    PutNum(info->prog_b, 0U, ' ');
    Put(info->long_ending ? ", long ending" : ", short ending");
    EndLine();
  }

  Put("--- ");
  Put(info->section);
  if (info->bar != 0U)
  {
    Put(" bar ");
    PutNum(info->bar, 0U, ' ');
  }
  if (info->chord[0] != '\0')
  {
    Put(" (");
    Put(info->chord);
    PutChar(')');
  }
  EndLine();
}

void Trace_Event(uint32_t time, const Music_Event *event, uint8_t loud, uint32_t step_ms)
{
  const char *name = "?";
  uint8_t shift = 0U;

  PutTime(time);
  Put("  ");

  if (event->frequency == 0U)
  {
    PutPadded("rest", 5U);
    PutPadded("", 8U);
  }
  else
  {
    /* An exact match wins; COMPOSER_OCTAVE_SHIFT = 1 doubles every frequency */
    for (uint8_t i = 0U; i < sizeof(notes) / sizeof(notes[0]); i++)
    {
      if (notes[i].hz == event->frequency)
      {
        name = notes[i].name;
        shift = 0U;
        break;
      }
      if ((uint16_t)(notes[i].hz * 2U) == event->frequency)
      {
        name = notes[i].name;
        shift = 1U;
      }
    }
    PutPadded(name, 4U);
    PutChar(shift ? '+' : ' ');
    PutNum(event->frequency, 4U, ' ');
    Put(" Hz ");
  }

  PutNum(event->steps, 2U, ' ');
  Put(" st x");
  PutNum(step_ms, 3U, ' ');
  Put(" ms  ");
  if (event->frequency != 0U)
  {
    Put(loud ? "LOUD " : "soft ");
  }

  if ((event->flags & MUSIC_ACCENT) != 0U)  { PutChar('a'); }
  if ((event->flags & MUSIC_STACCATO) != 0U) { PutChar('s'); }
  if ((event->flags & MUSIC_GLIDE) != 0U)   { PutChar('g'); }
  if ((event->flags & MUSIC_ARPEGGIO) != 0U) { PutChar('r'); }
  if ((event->flags & MUSIC_PIANO) != 0U)   { PutChar('p'); }
  if ((event->flags & MUSIC_FORTE) != 0U)   { PutChar('f'); }
  EndLine();
}

void Trace_Update(void)
{
  if ((head != tail) && ((huart2.Instance->SR & UART_FLAG_TXE) != 0U))
  {
    huart2.Instance->DR = ring[tail];
    tail = (uint16_t)((tail + 1U) & (RING_SIZE - 1U));
  }
}

#endif /* TRACE_ENABLED */
