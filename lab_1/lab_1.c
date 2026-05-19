#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define M 150          // число узлов
#define K 500          // число временных шагов
#define L 1.0          // длина области
#define A 1.0          // скорость переноса в уравнении теплопроводности
#define H (L / (M - 1))
#define TAU (0.4 * H / A)
/*разностная схема крест*/
void init(double u0[], double x[]) { // начальные условия
    for (int m = 0; m < M; ++m) {
        x[m] = m * H;
        u0[m] = exp(-25.0 * (x[m] - 0.5) * (x[m] - 0.5));
    }
}

void apply_boundary(double u[]) { // границы
    u[0] = 0.0;
    u[M - 1] = 0.0;
}

int main() {
    double *u_prev = (double*)malloc(M * sizeof(double)); // выделяю память под 3 слоя u
    double *u_curr = (double*)malloc(M * sizeof(double));
    double *u_next = (double*)malloc(M * sizeof(double));
    double *x = (double*)malloc(M * sizeof(double)); // выделяю память под x

    if (!u_prev || !u_curr || !u_next || !x) {
        printf("Ошибка выделения памяти\n");
        return 1;
    }

    init(u_prev, x);
    apply_boundary(u_prev);

    // первый слой по времени:
    u_curr[0] = 0.0;
    u_curr[M - 1] = 0.0;
    for (int m = 1; m < M - 1; ++m) {
        u_curr[m] = u_prev[m] - 0.5 * (A * TAU / H) * (u_prev[m + 1] - u_prev[m - 1]);
    }
    apply_boundary(u_curr);

    for (int k = 1; k < K; ++k) {
        u_next[0] = 0.0;
        u_next[M - 1] = 0.0;

        for (int m = 1; m < M - 1; ++m) {
            u_next[m] = u_prev[m] - (A * TAU / H) * (u_curr[m + 1] - u_curr[m - 1]);
        }

        apply_boundary(u_next);
        double *tmp = u_prev;
        u_prev = u_curr;
        u_curr = u_next;
        u_next = tmp;
    }

    printf("Решение(через каждые 5 точек):\n");
    for (int m = 0; m < M; m += 5) {
        printf("x = %.3f, u = %.6f\n", x[m], u_curr[m]);
    }

    free(u_prev); // освобождаю память
    free(u_curr);
    free(u_next);
    free(x);

    return 0;
}