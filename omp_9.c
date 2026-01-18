#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>
#include <limits.h>

int main() {
    int rows, cols;

    printf("Введите количество строк матрицы: ");
    scanf("%d", &rows);
    printf("Введите количество столбцов матрицы: ");
    scanf("%d", &cols);

    // Создаем матрицу
    int **matrix = malloc(rows * sizeof(int*));
    for (int i = 0; i < rows; i++) {
        matrix[i] = malloc(cols * sizeof(int));
    }

    // Заполняем случайными числами (верхний треугольник)
    srand(time(NULL));
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            matrix[i][j] = rand() % 1000;
        }
    }

    // ВАРИАНТ 0: Последовательный алгоритм (базовый)
    int result0 = INT_MIN;
    double start0 = omp_get_wtime();

    for (int i = 0; i < rows; i++) {
        int min_in_row = INT_MAX;
        for (int j = 0; j < cols; j++) {
            if (matrix[i][j] < min_in_row) {
                min_in_row = matrix[i][j];
            }
        }
        if (min_in_row > result0 && min_in_row != INT_MAX) {
            result0 = min_in_row;
        }
    }

    double time0 = omp_get_wtime() - start0;

    // ВАРИАНТ 1: Без вложенного параллелизма (только внешний цикл)
    int result1 = INT_MIN;
    double start1 = omp_get_wtime();

    #pragma omp parallel for reduction(max:result1)
    for (int i = 0; i < rows; i++) {
        int min_in_row = INT_MAX;
        for (int j = 0; j < cols; j++) {
            if (matrix[i][j] < min_in_row) {
                min_in_row = matrix[i][j];
            }
        }
        if (min_in_row > result1 && min_in_row != INT_MAX) {
            result1 = min_in_row;
        }
    }

    double time1 = omp_get_wtime() - start1;

    // ВАРИАНТ 2: С вложенным параллелизмом
    double start2 = omp_get_wtime();

    // Включаем поддержку вложенного параллелизма
    omp_set_nested(1);
    omp_set_max_active_levels(2);

    int globalMax = INT_MIN;

    #pragma omp parallel for default(none) shared(matrix, rows, cols) reduction(max:globalMax)
    for (int i = 0; i < rows; ++i) {
        int rowMin = INT_MAX;

        #pragma omp parallel for  default(none) shared(matrix, i, cols) reduction(min:rowMin)
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] < rowMin) rowMin = matrix[i][j];
        }

        if (rowMin > globalMax && rowMin != INT_MAX) {
            globalMax = rowMin;
        }
    }
    double time2 = omp_get_wtime() - start2;

    double start4_4 = omp_get_wtime();
    int result4_4 = INT_MIN;
    int globalMax4_4 = INT_MIN;

    #pragma omp parallel for default(none) shared(matrix, rows, cols) reduction(max:globalMax4_4) num_threads(4)
    for (int i = 0; i < rows; ++i) {
        int rowMin = INT_MAX;

        #pragma omp parallel for default(none) shared(matrix, i, cols) reduction(min:rowMin) num_threads(4)
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] < rowMin) rowMin = matrix[i][j];
        }

        if (rowMin > globalMax4_4 && rowMin != INT_MAX) {
            globalMax4_4 = rowMin;
        }
    }

    double time4_4 = omp_get_wtime() - start4_4;

    double start8_2 = omp_get_wtime();
    int result8_2 = INT_MIN;
    int globalMax8_2 = INT_MIN;

    #pragma omp parallel for default(none) shared(matrix, rows, cols) reduction(max:globalMax8_2) num_threads(8)
    for (int i = 0; i < rows; ++i) {
        int rowMin = INT_MAX;

        #pragma omp parallel for default(none) shared(matrix, i, cols) reduction(min:rowMin) num_threads(2)
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] < rowMin) rowMin = matrix[i][j];
        }

        if (rowMin > globalMax8_2 && rowMin != INT_MAX) {
            globalMax8_2 = rowMin;
        }
    }

    double time8_2 = omp_get_wtime() - start8_2;

    double start2_8 = omp_get_wtime();
    int result2_8 = INT_MIN;
    int globalMax2_8 = INT_MIN;

    #pragma omp parallel for default(none) shared(matrix, rows, cols) reduction(max:globalMax2_8) num_threads(2)
    for (int i = 0; i < rows; ++i) {
        int rowMin = INT_MAX;

        #pragma omp parallel for default(none) shared(matrix, i, cols) reduction(min:rowMin) num_threads(8)
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] < rowMin) rowMin = matrix[i][j];
        }

        if (rowMin > globalMax2_8 && rowMin != INT_MAX) {
            globalMax2_8 = rowMin;
        }
    }

    double time2_8 = omp_get_wtime() - start2_8;

    printf("N,threads,method,time\n");
    printf("%d,%d, secuantial,%.6fс\n", rows, 1, time0);
    printf("%d,%d, parallel,%.6fс\n", rows, 1, time1);
    printf("%d,%d, subcicle,%.6fс\n", rows, 1, time2);
    printf("%d,%d, 4_4,%.6fс\n", rows, 1, time4_4);
    printf("%d,%d, 8_2,%.6fс\n", rows, 1, time8_2);
    printf("%d,%d, 2_8,%.6fс\n", rows, 1, time2_8);

    // Освобождаем память
    for (int i = 0; i < rows; i++) {
        free(matrix[i]);
    }
    free(matrix);

    return 0;
}
