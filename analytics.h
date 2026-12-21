/* Автор: Гаршин Е.С. */

#ifndef _ANALYTICS_H
#define _ANALYTICS_H

/*
 * Модуль аналитики событий сервера печати:
 * analytics_find_min_jobs - находит индекс записи с минимальным значением jobs
 * analytics_sort_jobs_desc - сортирует массив событий по jobs по убыванию
 */

#include "event.h"

int analytics_find_min_jobs(const Event* pevents, int count);
void analytics_sort_jobs_desc(Event* pevents, int count);

#endif#pragma once
