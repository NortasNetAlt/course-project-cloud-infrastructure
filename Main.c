#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <locale.h>

#define MAX_N 100

typedef struct {
    int time;
    float q_iop;
    float q_srv;
    float q_ram;
    int ok_iop;
    int ok_srv;
    int ok_ram;
    int state_iop;
    int state_srv;
    int state_ram;
    int incident;
} AnalysisResult;

typedef struct {
    int time;
    int type;
    float value;
    int count;
    int duration;
} Incident;

int load_from_file(const char *filename, int times[], float iop[], float srv[], float ram[], int max_n);
float calc_relative_change(float prev, float curr, int *ok);
int get_state(float q, float threshold);
int check_incident(int s_iop, int s_srv, int s_ram);
int analyze_all(const int times[], const float iop[], const float srv[], const float ram[],
                int n, int k, float threshold, AnalysisResult results[], Incident incidents[]);
int save_incidents(const char *filename, const Incident incidents[], int inc_count, int k, float threshold);

int main(void) {
    int times[MAX_N];
    float iop[MAX_N], srv[MAX_N], ram[MAX_N];
    AnalysisResult results[MAX_N];
    Incident incidents[MAX_N];

    char filename[100] = "input.txt";
    const char *state_names[3] = { "СНИЖЕНИЕ", "НОРМА", "РОСТ" };

    int n = 0;
    int k = 2;
    float L = 2.0f;
    int inc_count = 0;
    int analyzed = 0;
    int choice = -1;
    int i;

    setlocale(LC_CTYPE, "Russian");

    printf("Программа контроля облачной инфраструктуры (Вариант 11 - КТ3)\n");
    printf("Компоненты: IOP, SRV, RAM | Показатель Q: относительное изменение (%%)\n");
    printf("Формат файла: значение время компонент (разделитель - пробел)\n");

    while (choice != 0) {
        printf("\n--- Меню ---\n");
        printf("Текущие параметры: файл = %s, отсчётов = %d, k = %d, L = %.1f%%\n",
               filename, n, k, L);
        printf("1 - Загрузить данные из файла\n");
        printf("2 - Изменить параметры (k и L)\n");
        printf("3 - Выполнить анализ и вывести результаты\n");
        printf("4 - Сохранить инциденты в файл incidents.txt\n");
        printf("0 - Выход\n");
        printf("Выберите пункт: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода пункта меню.\n");
            return 1;
        }

        if (choice == 1) {
            printf("Введите имя файла (например, input.txt): ");
            if (scanf("%99s", filename) != 1) {
                printf("Ошибка чтения имени файла.\n");
                continue;
            }

            n = load_from_file(filename, times, iop, srv, ram, MAX_N);
            if (n <= 0) {
                printf("Не удалось загрузить файл \"%s\" (проверьте путь и формат данных).\n", filename);
                n = 0;
                analyzed = 0;
            } else {
                analyzed = 0;
                printf("Загружено отсчётов: %d\n\n", n);
                printf("Время\tIOP\tSRV\tRAM\n");
                for (i = 0; i < n; i++) {
                    printf("%d\t%.1f\t%.1f\t%.1f\n", times[i], iop[i], srv[i], ram[i]);
                }
            }
        } else if (choice == 2) {
            int new_k;
            float new_l;
            printf("Введите шаг сравнения k (>= 1): ");
            if (scanf("%d", &new_k) != 1 || new_k < 1) {
                printf("Ошибка: k должно быть >= 1.\n");
                continue;
            }
            printf("Введите порог L (> 0): ");
            if (scanf("%f", &new_l) != 1 || new_l <= 0.0f) {
                printf("Ошибка: L должно быть > 0.\n");
                continue;
            }
            k = new_k;
            L = new_l;
            analyzed = 0;
            printf("Параметры обновлены: k = %d, L = %.1f%%\n", k, L);
        } else if (choice == 3) {
            if (n == 0) {
                printf("Сначала загрузите данные из файла (пункт 1).\n");
                continue;
            }
            if (k >= n) {
                printf("Недостаточно отсчётов (%d) для шага k = %d.\n", n, k);
                continue;
            }

            inc_count = analyze_all(times, iop, srv, ram, n, k, L, results, incidents);
            analyzed = 1;

            printf("\nПоказатель Q (%%) и состояния (k = %d, L = %.1f):\n", k, L);
            printf("Время\tIOP\t\t\tSRV\t\t\tRAM\n");
            for (i = 0; i < n; i++) {
                if (i < k) {
                    printf("%d\t-\t\t\t-\t\t\t-\n", times[i]);
                } else {
                    printf("%d\t", results[i].time);

                    if (results[i].ok_iop)
                        printf("%.2f%% (%s)\t\t", results[i].q_iop, state_names[results[i].state_iop + 1]);
                    else
                        printf("Ошибка (X=0)\t\t");

                    if (results[i].ok_srv)
                        printf("%.2f%% (%s)\t\t", results[i].q_srv, state_names[results[i].state_srv + 1]);
                    else
                        printf("Ошибка (X=0)\t\t");

                    if (results[i].ok_ram)
                        printf("%.2f%% (%s)\n", results[i].q_ram, state_names[results[i].state_ram + 1]);
                    else
                        printf("Ошибка (X=0)\n");
                }
            }

            printf("\nИнциденты (противоположные тенденции):\n");
            if (inc_count == 0) {
                printf("Инцидентов не обнаружено.\n");
            } else {
                printf("Время\tТип\tЗначение Q\tКол-во\tДлительность\n");
                for (i = 0; i < inc_count; i++) {
                    printf("%d\t%d\t%.2f%%\t\t%d\t%d\n",
                           incidents[i].time,
                           incidents[i].type,
                           incidents[i].value,
                           incidents[i].count,
                           incidents[i].duration);
                }
            }
        } else if (choice == 4) {
            if (!analyzed) {
                printf("Сначала выполните анализ (пункт 3).\n");
                continue;
            }
            if (save_incidents("incidents.txt", incidents, inc_count, k, L)) {
                printf("Журнал инцидентов сохранён в файл incidents.txt (записей: %d).\n", inc_count);
            } else {
                printf("Ошибка записи в файл incidents.txt.\n");
            }
        } else if (choice != 0) {
            printf("Неверный пункт меню.\n");
        }
    }

    return 0;
}

int load_from_file(const char *filename, int times[], float iop[], float srv[], float ram[], int max_n) {
    FILE *fp = fopen(filename, "r");
    float val;
    int t;
    char comp[16];
    int n = 0;
    int has_iop = 0, has_srv = 0, has_ram = 0;
    int cur_time = -1;
    int res;

    if (fp == NULL) {
        return -1;
    }

    while ((res = fscanf(fp, "%f %d %15s", &val, &t, comp)) == 3) {
        if (n >= max_n || t < 1) {
            fclose(fp);
            return -1;
        }

        if (!has_iop && !has_srv && !has_ram) {
            cur_time = t;
        } else if (t != cur_time) {
            fclose(fp);
            return -1;
        }

        if (strcmp(comp, "IOP") == 0) {
            iop[n] = val;
            has_iop = 1;
        } else if (strcmp(comp, "SRV") == 0) {
            srv[n] = val;
            has_srv = 1;
        } else if (strcmp(comp, "RAM") == 0) {
            ram[n] = val;
            has_ram = 1;
        } else {
            fclose(fp);
            return -1;
        }

        if (has_iop && has_srv && has_ram) {
            times[n] = cur_time;
            n++;
            has_iop = 0;
            has_srv = 0;
            has_ram = 0;
        }
    }

    fclose(fp);

    if (res != EOF || has_iop || has_srv || has_ram) {
        return -1;
    }

    return n;
}

float calc_relative_change(float prev, float curr, int *ok) {
    if (prev == 0.0f) {
        *ok = 0;
        return 0.0f;
    }
    *ok = 1;
    return 100.0f * (curr - prev) / prev;
}

/* Определение состояния компонента по порогу L */
int get_state(float q, float threshold) {
    if (q > threshold) {
        return 1;
    }
    if (q < -threshold) {
        return -1;
    }
    return 0;
}

int check_incident(int s_iop, int s_srv, int s_ram) {
    int has_rise = (s_iop == 1 || s_srv == 1 || s_ram == 1);
    int has_fall = (s_iop == -1 || s_srv == -1 || s_ram == -1);
    return (has_rise && has_fall) ? 1 : 0;
}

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
        } else {
            dur = 0;
        }
    }

    return inc_count;
}

int save_incidents(const char *filename, const Incident incidents[], int inc_count, int k, float threshold) {
    FILE *fp = fopen(filename, "w");
    int i;

    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "Журнал инцидентов (Вариант 11, k = %d, L = %.1f%%)\n", k, threshold);
    if (inc_count == 0) {
        fprintf(fp, "Инцидентов не обнаружено.\n");
    } else {
        fprintf(fp, "Время\tТип\tЗначение Q\tКол-во\tДлительность\n");
        for (i = 0; i < inc_count; i++) {
            fprintf(fp, "%d\t%d\t%.2f%%\t\t%d\t%d\n",
                    incidents[i].time,
                    incidents[i].type,
                    incidents[i].value,
                    incidents[i].count,
                    incidents[i].duration);
        }
    }

    fclose(fp);
    return 1;
}
