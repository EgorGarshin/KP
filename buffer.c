/* Автор: Гаршин Е.С. */

/*
 * Реализация буферизации событий сервера печати и архивации:
 * buffer_event_minutes - переводит время события в минуты от начала суток
 * buffer_window_span - вычисляет интервал времени между первым и последним событием
 * buffer_should_archive - проверяет выполнение >= 2 из 3 условий архивации
 * buffer_append_archive - дописывает одно событие в файл архива
 * buffer_init - обнуляет буфер и счётчики статистики
 * buffer_process - проверяет дубликаты, добавляет событие и запускает архивацию
 * buffer_flush - переносит записи в архив и сбрасывает состояние буфера
 * buffer_get_received / buffer_get_duplicates / buffer_get_archived - геттеры статистики
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>

#include "buffer.h"

int buffer_event_minutes(const Event* pevent);
int buffer_window_span(const PrintBuffer* pbuf, int event_min);
int buffer_should_archive(const PrintBuffer* pbuf, int event_min);
int buffer_append_archive(const Event* pevent);

/*
 * Переводит время события в минуты от начала суток.
 * pevent - указатель на событие
 * возвращает минуты в диапазоне [0; 1439]
 */
int buffer_event_minutes(const Event* pevent)
{
	return pevent->h * EVENT_MINUTES_IN_HOUR + pevent->m;
}

/*
 * Вычисляет интервал времени между первым событием в буфере и текущим.
 * pbuf - указатель на буфер
 * event_min - время текущего события в минутах от 00:00
 * возвращает кратчайший интервал в минутах
 */
int buffer_window_span(const PrintBuffer* pbuf, int event_min)
{
	int span;

	if (pbuf == NULL || !pbuf->has_time_window) {
		return 0;
	}

	if (event_min >= pbuf->first_minutes) {
		span = event_min - pbuf->first_minutes;
	}
	else {
		span = (EVENT_MINUTES_IN_DAY - pbuf->first_minutes) + event_min;
	}

	return span;
}

/*
 * Проверяет правило архивации: срабатывает при выполнении >= 2 из 3 условий
 * (60 минут, 50 записей, заполнение 80%).
 * pbuf - указатель на буфер
 * event_min - время текущего события в минутах от 00:00
 * возвращает 1, если архивация нужна, иначе 0
 */
int buffer_should_archive(const PrintBuffer* pbuf, int event_min)
{
	int conditions_met;
	int fill_threshold;
	int span;

	if (pbuf == NULL || pbuf->count <= 0) {
		return 0;
	}

	conditions_met = 0;
	span = buffer_window_span(pbuf, event_min);
	fill_threshold = (BUFFER_CAPACITY * BUFFER_ARCHIVE_PERCENT) / BUFFER_PERCENT_SCALE;

	if (fill_threshold < 1) {
		fill_threshold = 1;
	}

	if (span >= BUFFER_ARCHIVE_INTERVAL_MIN) {
		conditions_met++;
	}

	if (pbuf->count >= BUFFER_CAPACITY) {
		conditions_met++;
	}

	if (pbuf->count >= fill_threshold) {
		conditions_met++;
	}

	if (conditions_met >= BUFFER_ARCHIVE_MIN_CONDITIONS) {
		return 1;
	}

	return 0;
}

/*
 * Дописывает одно событие сервера печати в текстовый файл архива.
 * pevent - указатель на событие
 * возвращает 1 при успехе, 0 при ошибке открытия файла
 */
int buffer_append_archive(const Event* pevent)
{
	FILE* pfile;

	if (pevent == NULL) {
		return 0;
	}

	pfile = fopen(BUFFER_ARCHIVE_FILE, "a");

	if (pfile == NULL) {
		return 0;
	}

	fprintf(pfile, "%02d:%02d %s %ld %ld\n", pevent->h, pevent->m, pevent->node, pevent->jobs, pevent->errors);
	fclose(pfile);

	return 1;
}

/*
 * Инициализирует буфер и сбрасывает счётчики статистики.
 * pbuf - указатель на буфер
 */
void buffer_init(PrintBuffer* pbuf)
{
	if (pbuf == NULL) {
		return;
	}

	pbuf->count = 0;
	pbuf->first_minutes = 0;
	pbuf->last_minutes = 0;
	pbuf->has_time_window = 0;
	pbuf->received = 0;
	pbuf->duplicates = 0;
	pbuf->archived = 0;
}

/*
 * Обрабатывает входящее событие: фильтрует дубликаты, помещает в буфер
 * и при выполнении >= 2 из 3 условий архивирует содержимое буфера.
 * pbuf - указатель на буфер
 * pevent - указатель на входящее событие
 * возвращает 1 при обработке, 0 при некорректных указателях
 */
int buffer_process(PrintBuffer* pbuf, const Event* pevent)
{
	int event_min;

	if (pbuf == NULL || pevent == NULL) {
		return 0;
	}

	pbuf->received++;

	if (event_is_duplicate(pevent, pbuf->items, pbuf->count)) {
		pbuf->duplicates++;
		return 1;
	}

	event_min = buffer_event_minutes(pevent);

	if (pbuf->count > 0 && buffer_should_archive(pbuf, event_min)) {
		buffer_flush(pbuf);
	}

	if (pbuf->count < BUFFER_CAPACITY) {
		if (pbuf->count == 0) {
			pbuf->first_minutes = event_min;
			pbuf->has_time_window = 1;
		}
		pbuf->items[pbuf->count] = *pevent;
		pbuf->count++;
		pbuf->last_minutes = event_min;
	}

	return 1;
}

/*
 * Переносит все накопленные записи в архив и сбрасывает буфер.
 * pbuf - указатель на буфер
 * возвращает количество заархивированных записей за этот вызов
 */
int buffer_flush(PrintBuffer* pbuf)
{
	int i;
	int flushed;

	if (pbuf == NULL || pbuf->count <= 0) {
		return 0;
	}

	flushed = 0;

	for (i = 0; i < pbuf->count; i++) {
		if (buffer_append_archive(&pbuf->items[i])) {
			pbuf->archived++;
			flushed++;
		}
	}

	pbuf->count = 0;
	pbuf->first_minutes = 0;
	pbuf->last_minutes = 0;
	pbuf->has_time_window = 0;

	return flushed;
}

/*
 * Возвращает общее количество полученных записей.
 */
int buffer_get_received(const PrintBuffer* pbuf)
{
	if (pbuf == NULL) {
		return 0;
	}

	return pbuf->received;
}

/*
 * Возвращает количество отброшенных дубликатов.
 */
int buffer_get_duplicates(const PrintBuffer* pbuf)
{
	if (pbuf == NULL) {
		return 0;
	}

	return pbuf->duplicates;
}

/*
 * Возвращает количество записанных в архив событий.
 */
int buffer_get_archived(const PrintBuffer* pbuf)
{
	if (pbuf == NULL) {
		return 0;
	}

	return pbuf->archived;
}