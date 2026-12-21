/* Автор: Гаршин Е.С. */

#ifndef _BUFFER_H
#define _BUFFER_H

/*
 * Модуль буферизации событий сервера печати и архивации:
 * Регламент архивации: срабатывает при выполнении >= 2 из 3 условий:
 *   1) интервал времени в буфере >= 60 минут
 *   2) число записей в буфере >= 50
 *   3) заполнение буфера >= 80%
 */

#include "event.h"

#define BUFFER_CAPACITY 50
#define BUFFER_ARCHIVE_PERCENT 80
#define BUFFER_PERCENT_SCALE 100
#define BUFFER_ARCHIVE_INTERVAL_MIN 60
#define BUFFER_ARCHIVE_MIN_CONDITIONS 2
#define BUFFER_ARCHIVE_FILE "print_archive.txt"

typedef struct PrintBuffer {
	Event items[BUFFER_CAPACITY];    /* массив событий в буфере */
	int count;                       /* текущее число записей в буфере */
	int first_minutes;               /* время первого события в буфере (минуты от 00:00) */
	int last_minutes;                /* время последнего события в буфере (минуты от 00:00) */
	int has_time_window;             /* признак инициализации временного окна (0/1) */
	int received;                    /* всего получено записей */
	int duplicates;                  /* отброшено как дубликаты */
	int archived;                    /* всего записано в архив */
} PrintBuffer;

void buffer_init(PrintBuffer* pbuf);
int buffer_process(PrintBuffer* pbuf, const Event* pevent);
int buffer_flush(PrintBuffer* pbuf);
int buffer_get_received(const PrintBuffer* pbuf);
int buffer_get_duplicates(const PrintBuffer* pbuf);
int buffer_get_archived(const PrintBuffer* pbuf);

#endif#pragma once
