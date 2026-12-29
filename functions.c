#define _CRT_SECURE_NO_WARNINGS
#include "functions.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// Читает данные (IOP, SRV, RAM) из файла, проверяет формат, полноту и дубликаты, сортирует по времени.
// Возвращает: >0 — число отсчётов, 0 — пустой файл, -1 — ошибка файла/формата, -2 — переполнение max_n.
int load_from_file(const char* filename, int times[], float iop[], float srv[], float ram[], int max_n) {
    FILE* fp;
    int has_iop[MAX_N] = { 0 };
    int has_srv[MAX_N] = { 0 };
    int has_ram[MAX_N] = { 0 };
    float val;
    int t;
    char comp[16];
    int n = 0;
    int res;
    int read_err;
    int i, j;

    if (filename == NULL || times == NULL || iop == NULL || srv == NULL || ram == NULL || max_n <= 0) {
        return -1;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        return -1;
    }

    if (max_n > MAX_N) {
        max_n = MAX_N;
    }

    while ((res = fscanf(fp, "%f %d %15s", &val, &t, comp)) == 3) {
        int idx = -1;

        if (t < 1) {
            fclose(fp);
            return -1;
        }

        for (i = 0; i < n; i++) {
            if (times[i] == t) {
                idx = i;
                break;
            }
        }

        if (idx == -1) {
            if (n >= max_n) {
                fclose(fp);
                return -2;
            }
            idx = n;
            times[idx] = t;
            n++;
        }

        if (strcmp(comp, "IOP") == 0) {
            if (has_iop[idx]) {
                fclose(fp);
                return -1;
            }
            iop[idx] = val;
            has_iop[idx] = 1;
        }
        else if (strcmp(comp, "SRV") == 0) {
            if (has_srv[idx]) {
                fclose(fp);
                return -1;
            }
            srv[idx] = val;
            has_srv[idx] = 1;
        }
        else if (strcmp(comp, "RAM") == 0) {
            if (has_ram[idx]) {
                fclose(fp);
                return -1;
            }
            ram[idx] = val;
            has_ram[idx] = 1;
        }
        else {
            fclose(fp);
            return -1;
        }
    }

    read_err = (res != EOF || ferror(fp));
    if (fclose(fp) == EOF || read_err) {
        return -1;
    }

    for (i = 0; i < n; i++) {
        if (!has_iop[i] || !has_srv[i] || !has_ram[i]) {
            return -1;
        }
    }

    // Сортировка отсчётов по возрастанию времени t
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (times[j] > times[j + 1]) {
                int tmp_t = times[j];
                float tmp_v;

                times[j] = times[j + 1];
                times[j + 1] = tmp_t;

                tmp_v = iop[j];
                iop[j] = iop[j + 1];
                iop[j + 1] = tmp_v;

                tmp_v = srv[j];
                srv[j] = srv[j + 1];
                srv[j + 1] = tmp_v;

                tmp_v = ram[j];
                ram[j] = ram[j + 1];
                ram[j + 1] = tmp_v;
            }
        }
    }

    return n;
}

// Считает относительное изменение Q = 100 * (curr - prev) / prev (%).
// В *ok записывает 1 при успехе или 0, если prev == 0 (защита от деления на ноль).
float calc_relative_change(float prev, float curr, int* ok) {
    if (prev == 0.0f) {
        *ok = 0;
        return 0.0f;
    }
    *ok = 1;
    return 100.0f * (curr - prev) / prev;
}

// Определяет состояние компонента по порогу L: 1 (рост), -1 (снижение), 0 (норма).
int get_state(float q, float threshold) {
    if (q > threshold) {
        return 1;
    }
    if (q < -threshold) {
        return -1;
    }
    return 0;
}

// Проверяет условие инцидента «противоположные тенденции»: есть хотя бы один рост (1) и хотя бы одно снижение (-1).
int check_incident(int s_iop, int s_srv, int s_ram) {
    int has_rise = (s_iop == 1 || s_srv == 1 || s_ram == 1);
    int has_fall = (s_iop == -1 || s_srv == -1 || s_ram == -1);
    if (has_rise && has_fall) {
        return 1;
    }
    else {
        return 0;
    }
}

// Анализирует все отсчёты с шагом k и порогом L: заполняет results и массив инцидентов incidents.
// Возвращает количество найденных инцидентов.
int analyze_all(const int times[], const float iop[], const float srv[], const float ram[],
    int n, int k, float threshold, AnalysisResult results[], Incident incidents[]) {
    int i;
    int inc_count = 0;
    int dur = 0;

    for (i = 0; i < n; i++) {
        results[i].time = times[i];
        results[i].q_iop = 0.0f;
        results[i].q_srv = 0.0f;
        results[i].q_ram = 0.0f;
        results[i].ok_iop = 0;
        results[i].ok_srv = 0;
        results[i].ok_ram = 0;
        results[i].state_iop = 0;
        results[i].state_srv = 0;
        results[i].state_ram = 0;
        results[i].incident = 0;

        if (i < k) {
            continue;
        }

        results[i].q_iop = calc_relative_change(iop[i - k], iop[i], &results[i].ok_iop);
        results[i].q_srv = calc_relative_change(srv[i - k], srv[i], &results[i].ok_srv);
        results[i].q_ram = calc_relative_change(ram[i - k], ram[i], &results[i].ok_ram);

        if (results[i].ok_iop) results[i].state_iop = get_state(results[i].q_iop, threshold);
        if (results[i].ok_srv) results[i].state_srv = get_state(results[i].q_srv, threshold);
        if (results[i].ok_ram) results[i].state_ram = get_state(results[i].q_ram, threshold);

        results[i].incident = check_incident(results[i].state_iop, results[i].state_srv, results[i].state_ram);

        if (results[i].incident) {
            int cnt = 0;
            float max_q = 0.0f;

            dur++;
            if (results[i].state_iop != 0) {
                cnt++;
                if (fabsf(results[i].q_iop) > fabsf(max_q)) max_q = results[i].q_iop;
            }
            if (results[i].state_srv != 0) {
                cnt++;
                if (fabsf(results[i].q_srv) > fabsf(max_q)) max_q = results[i].q_srv;
            }
            if (results[i].state_ram != 0) {
                cnt++;
                if (fabsf(results[i].q_ram) > fabsf(max_q)) max_q = results[i].q_ram;
            }

            incidents[inc_count].time = times[i];
            incidents[inc_count].type = 1;
            incidents[inc_count].value = max_q;
            incidents[inc_count].count = cnt;
            incidents[inc_count].duration = dur;
            inc_count++;
        }
        else {
            dur = 0;
        }
    }

    return inc_count;
}

// Сохраняет журнал инцидентов в текстовый файл с проверкой аргументов, каждого fprintf, ferror и fclose.
// Возвращает 1 при успехе или 0 при ошибке.
int save_incidents(const char* filename, const Incident incidents[], int inc_count, int k, float threshold) {
    FILE* fp;
    int i;
    int write_ok = 1;

    if (filename == NULL || inc_count < 0 || (inc_count > 0 && incidents == NULL)) {
        return 0;
    }

    fp = fopen(filename, "w");
    if (fp == NULL) {
        return 0;
    }

    if (fprintf(fp, "Журнал инцидентов (Вариант 11, k = %d, L = %.1f%%)\n", k, threshold) < 0) {
        write_ok = 0;
    }

    if (write_ok) {
        if (inc_count == 0) {
            if (fprintf(fp, "Инцидентов не обнаружено.\n") < 0) {
                write_ok = 0;
            }
        }
        else {
            if (fprintf(fp, "Время\tТип\tЗначение Q\tКол-во\tДлительность\n") < 0) {
                write_ok = 0;
            }
            for (i = 0; i < inc_count && write_ok; i++) {
                if (fprintf(fp, "%d\t%d\t%.2f%%\t\t%d\t%d\n",
                    incidents[i].time, incidents[i].type, incidents[i].value,
                    incidents[i].count, incidents[i].duration) < 0) {
                    write_ok = 0;
                }
            }
        }
    }

    if (ferror(fp)) {
        write_ok = 0;
    }

    if (fclose(fp) == EOF) {
        write_ok = 0;
    }

    return write_ok;
}
