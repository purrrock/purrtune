/**
  ******************************************************************************
  * @file    trace.h
  * @brief   Text log of what is playing, sent to USART2 (PA2, 115200 8N1)
  *
  *          Lines are put into a ring buffer and sent one byte at a time from
  *          Trace_Update(), so the music is never delayed by the UART.
  ******************************************************************************
  */
#ifndef __TRACE_H__
#define __TRACE_H__

#include <stdint.h>
#include "composer.h"
#include "music.h"

/* 0: no log, the functions below vanish */
#define TRACE_ENABLED  1U

#if TRACE_ENABLED

/* Call once after Music_Init(): prints the seed */
void Trace_Start(uint32_t seed);

/* A new bar was composed */
void Trace_Bar(const Composer_Info *info);

/* A note or a rest starts now */
void Trace_Event(uint32_t time, const Music_Event *event, uint8_t loud, uint32_t step_ms);

/* Call from the main loop: sends the next byte when the UART is ready */
void Trace_Update(void);

#else

#define Trace_Start(seed)                         ((void)0)
#define Trace_Bar(info)                           ((void)0)
#define Trace_Event(time, event, loud, step_ms)   ((void)0)
#define Trace_Update()                            ((void)0)

#endif

#endif /* __TRACE_H__ */
