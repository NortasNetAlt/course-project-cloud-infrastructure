#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "functions.h"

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
            int load_res;
            printf("Введите имя файла (например, input.txt): ");
            if (scanf("%99s", filename) != 1) {
                printf("Ошибка чтения имени файла.\n");
                continue;
            }

            load_res = load_from_file(filename, times, iop, srv, ram, MAX_N);
            if (load_res == -2) {
                printf("Ошибка: файл \"%s\" содержит больше %d отсчётов.\n", filename, MAX_N);
                n = 0;
                analyzed = 0;
            } else if (load_res <= 0) {
                printf("Не удалось загрузить файл \"%s\" (проверьте путь, формат и полноту данных).\n", filename);
                n = 0;
                analyzed = 0;
            } else {
                n = load_res;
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
