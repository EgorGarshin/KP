/* Автор: Гаршин Е.С, бТИИ-262 */

#ifndef _EVENT_H
#define _EVENT_H

/*
 * Модуль событий сервера печати:
 * event_parse - разбирает строку формата "час:минута node jobs errors"
 * event_is_duplicate - проверяет дубликат по node и jobs за окно 10 минут
 */

#define EVENT_NODE_MAX 32
#define EVENT_DUP_WINDOW_MIN 10
#define EVENT_MINUTES_IN_DAY 1440
#define EVENT_MINUTES_IN_HOUR 60
#define EVENT_HOURS_IN_DAY 24

typedef struct Event {
	int h;                        /* час события (0..23) */
	int m;                        /* минута события (0..59) */
	char node[EVENT_NODE_MAX];    /* идентификатор узла/сервера печати */
	long jobs;                    /* основной показатель: количество заданий печати */
	long errors;                  /* количество ошибок */
} Event;

int event_parse(const char* pline, Event* pevent);
int event_is_duplicate(const Event* pevent, const Event* pbuffer, int count);

#endif#pragma once
