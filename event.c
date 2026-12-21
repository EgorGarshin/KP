/* Автор: Гаршин Е.С. */

/*
 * Модуль разбора сообщений сервера печати и проверки дубликатов:
 * event_to_minutes - переводит часы и минуты события в минуты от начала суток
 * event_time_diff - вычисляет кратчайшую разницу во времени между событиями
 * event_parse - разбирает строку "час:минута node jobs errors" в структуру Event
 * event_is_duplicate - проверяет дубликат по node и jobs за окно 10 минут
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>

#include "event.h"

#define EVENT_PARSE_FIELDS 5
#define EVENT_FMT_MAX 64

int event_to_minutes(const Event* pevent);
int event_time_diff(const Event* pfirst, const Event* psecond);

/*
 * Переводит время события в минуты от начала суток.
 * pevent - указатель на событие
 * возвращает количество минут в диапазоне [0; 1439]
 */
int event_to_minutes(const Event* pevent)
{
	int total;

	total = pevent->h * EVENT_MINUTES_IN_HOUR + pevent->m;

	return total;
}

/*
 * Вычисляет минимальную разницу во времени между событиями в минутах.
 * pfirst - указатель на первое событие
 * psecond - указатель на второе событие
 * возвращает разницу во времени в минутах
 */
int event_time_diff(const Event* pfirst, const Event* psecond)
{
	int first_min;
	int second_min;
	int diff;

	first_min = event_to_minutes(pfirst);
	second_min = event_to_minutes(psecond);

	if (first_min >= second_min) {
		diff = first_min - second_min;
	}
	else {
		diff = second_min - first_min;
	}

	/* При переходе через полночь учитываем кратчайший интервал между событиями */
	if (diff > EVENT_MINUTES_IN_DAY / 2) {
		diff = EVENT_MINUTES_IN_DAY - diff;
	}

	return diff;
}

/*
 * Разбирает строку формата "час:минута node jobs errors" в структуру Event.
 * pline - входная строка сообщения
 * pevent - указатель на заполняемую структуру Event
 * возвращает 1 при успехе, 0 при ошибке формата или некорректных значениях
 */
int event_parse(const char* pline, Event* pevent)
{
	char fmt[EVENT_FMT_MAX];
	int parsed;

	if (pline == NULL || pevent == NULL) {
		return 0;
	}

	/* Ограничиваем длину имени узла, чтобы избежать переполнения массива */
	snprintf(fmt, sizeof(fmt), "%%d:%%d %%%ds %%ld %%ld", EVENT_NODE_MAX - 1);
	parsed = sscanf(pline, fmt, &pevent->h, &pevent->m, pevent->node, &pevent->jobs, &pevent->errors);

	if (parsed != EVENT_PARSE_FIELDS) {
		return 0;
	}

	if (pevent->h < 0 || pevent->h >= EVENT_HOURS_IN_DAY) {
		return 0;
	}

	if (pevent->m < 0 || pevent->m >= EVENT_MINUTES_IN_HOUR) {
		return 0;
	}

	if (pevent->jobs < 0 || pevent->errors < 0) {
		return 0;
	}

	return 1;
}

/*
 * Проверяет, является ли событие дубликатом записи в буфере за последние 10 минут.
 * pevent - проверяемое событие
 * pbuffer - массив событий в буфере
 * count - число записей в буфере
 * возвращает 1, если найден дубликат по узлу и значению jobs, иначе 0
 */
int event_is_duplicate(const Event* pevent, const Event* pbuffer, int count)
{
	int i;
	int diff;

	if (pevent == NULL || pbuffer == NULL || count <= 0) {
		return 0;
	}

	for (i = 0; i < count; i++) {
		diff = event_time_diff(pevent, &pbuffer[i]);

		if (diff <= EVENT_DUP_WINDOW_MIN) {
			if (strcmp(pevent->node, pbuffer[i].node) == 0 && pevent->jobs == pbuffer[i].jobs) {
				return 1;
			}
		}
	}

	return 0;
}