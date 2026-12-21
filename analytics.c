/* Автор: Гаршин Е.С. */

/*
 * Реализация модуля аналитики событий сервера печати:
 * analytics_find_min_jobs - возвращает индекс события с минимальным jobs
 * analytics_sort_jobs_desc - сортирует копию/массив событий по jobs по убыванию
 */

#include <stddef.h>

#include "analytics.h"

 /*
  * Находит индекс записи с минимальным значением jobs.
  * pevents - массив событий
  * count - количество элементов в массиве
  * возвращает индекс минимума или -1, если массив пуст/некорректен
  */
int analytics_find_min_jobs(const Event* pevents, int count)
{
	int i;
	int min_index;

	if (pevents == NULL || count <= 0) {
		return -1;
	}

	min_index = 0;

	for (i = 1; i < count; i++) {
		if (pevents[i].jobs < pevents[min_index].jobs) {
			min_index = i;
		}
	}

	return min_index;
}

/*
 * Сортирует массив событий по значению jobs по убыванию (устойчивый обмен).
 * pevents - массив событий
 * count - количество элементов в массиве
 */
void analytics_sort_jobs_desc(Event* pevents, int count)
{
	int i;
	int j;
	Event temp;

	if (pevents == NULL || count <= 1) {
		return;
	}

	for (i = 0; i < count - 1; i++) {
		for (j = 0; j < count - 1 - i; j++) {
			if (pevents[j].jobs < pevents[j + 1].jobs) {
				temp = pevents[j];
				pevents[j] = pevents[j + 1];
				pevents[j + 1] = temp;
			}
		}
	}
}