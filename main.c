/* Автор: Гаршин Е.С. */

/*
 * Главный модуль программы моделирования сервера печати:
 * print_greeting - выводит приветствие и правила работы программы
 * strip_newline - удаляет символы '\n' и '\r' в конце строки
 * is_exit_command - проверяет команду выхода ('exit' или пустая строка)
 * print_event - выводит одно событие в формате "час:минута node jobs errors"
 * print_analytics - выводит запись с минимумом jobs и сортировку по убыванию
 * print_summary - выводит итоговую статистику по полученным, дубликатам и архиву
 * main - управляет циклом чтения, буферизацией, архивацией и аналитикой
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "event.h"
#include "buffer.h"
#include "analytics.h"

#define LINE_BUF_MAX 256
#define SESSION_EVENTS_MAX 1024

void print_greeting(void);
void strip_newline(char* pline);
int is_exit_command(const char* pline);
void print_event(const Event* pevent);
void print_analytics(const Event* pevents, int count);
void print_summary(const PrintBuffer* pbuf);

/*
 * Выводит приветствие и краткое описание назначения программы.
 */
void print_greeting(void)
{
	printf("Моделирование работы сервера печати.\n");
	printf("Формат записи: час:минута node jobs errors (например: 09:15 print1 120 0).\n");
	printf("Дубликат: совпадение node и jobs при разнице времени <= 10 минут.\n");
	printf("Архивация: при выполнении >= 2 из 3 условий (60 мин, 50 записей, 80%%).\n");
	printf("Для завершения ввода введите пустую строку или 'exit'.\n\n");
}

/*
 * Удаляет завершающие символы '\n' и '\r' из строки.
 * pline - указатель на строку
 */
void strip_newline(char* pline)
{
	size_t len;

	if (pline == NULL) {
		return;
	}

	len = strlen(pline);

	while (len > 0 && (pline[len - 1] == '\n' || pline[len - 1] == '\r')) {
		pline[len - 1] = '\0';
		len--;
	}
}

/*
 * Проверяет, является ли строка командой завершения работы.
 * pline - указатель на строку
 * возвращает 1 при выходе, иначе 0
 */
int is_exit_command(const char* pline)
{
	if (pline == NULL) {
		return 1;
	}

	if (pline[0] == '\0') {
		return 1;
	}

	if (strcmp(pline, "exit") == 0) {
		return 1;
	}

	return 0;
}

/*
 * Выводит одно событие сервера печати в читаемом виде.
 * pevent - указатель на событие
 */
void print_event(const Event* pevent)
{
	if (pevent == NULL) {
		return;
	}

	printf("%02d:%02d %s jobs=%ld errors=%ld\n",
		pevent->h,
		pevent->m,
		pevent->node,
		pevent->jobs,
		pevent->errors);
}

/*
 * Выводит запись с минимальным значением jobs и сортировку по jobs по убыванию.
 * pevents - массив уникальных событий за сеанс
 * count - число событий в массиве
 */
void print_analytics(const Event* pevents, int count)
{
	Event sorted[SESSION_EVENTS_MAX];
	int min_idx;
	int copy_count;
	int i;

	if (pevents == NULL || count <= 0) {
		printf("\nАналитика: нет уникальных записей для анализа.\n");
		return;
	}

	copy_count = count;
	if (copy_count > SESSION_EVENTS_MAX) {
		copy_count = SESSION_EVENTS_MAX;
	}

	min_idx = analytics_find_min_jobs(pevents, copy_count);
	if (min_idx >= 0) {
		printf("\nЗапись с минимальным jobs: ");
		print_event(&pevents[min_idx]);
	}

	for (i = 0; i < copy_count; i++) {
		sorted[i] = pevents[i];
	}

	analytics_sort_jobs_desc(sorted, copy_count);

	printf("Записи, отсортированные по jobs по убыванию:\n");
	for (i = 0; i < copy_count; i++) {
		printf("  %d. ", i + 1);
		print_event(&sorted[i]);
	}
}

/*
 * Выводит итоговую статистику по работе буфера и архива.
 * pbuf - указатель на буфер
 */
void print_summary(const PrintBuffer* pbuf)
{
	if (pbuf == NULL) {
		return;
	}

	printf("\nИтоговая статистика:\n");
	printf("Получено записей: %d\n", buffer_get_received(pbuf));
	printf("Отброшено как дубликаты: %d\n", buffer_get_duplicates(pbuf));
	printf("Записано в архив: %d\n", buffer_get_archived(pbuf));
}

/*
 * Точка входа в программу.
 */
int main(void)
{
	char line[LINE_BUF_MAX];
	Event ev;
	Event session_events[SESSION_EVENTS_MAX];
	PrintBuffer buf;
	int session_count;
	int prev_duplicates;

#ifdef _WIN32
	system("chcp 65001 > nul");
#endif

	buffer_init(&buf);
	session_count = 0;
	print_greeting();

	while (fgets(line, sizeof(line), stdin) != NULL) {
		strip_newline(line);

		if (is_exit_command(line)) {
			break;
		}

		if (event_parse(line, &ev)) {
			prev_duplicates = buffer_get_duplicates(&buf);
			buffer_process(&buf, &ev);

			if (buffer_get_duplicates(&buf) == prev_duplicates && session_count < SESSION_EVENTS_MAX) {
				session_events[session_count] = ev;
				session_count++;
			}
		}
		else {
			printf("Некорректный формат сообщения. Ожидается: час:минута node jobs errors\n");
		}
	}

	buffer_flush(&buf);
	print_analytics(session_events, session_count);
	print_summary(&buf);

	return 0;
}