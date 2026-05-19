#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

#define M 10001          
#define K 2000           
#define L 1.0
#define A 1.0
#define H (L / (M - 1))
#define TAU (0.4 * H / A)
/* разностная схема крест
при изменении шага сетки сложность растет квадратично.  результаты замеров в приложенном файле*/

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    
    int base = M / size;
    int rem = M % size;
    int local_M = base + (rank < rem ? 1 : 0);
    int start_idx = rank * base + (rank < rem ? rank : rem);

    double *u_prev = (double*)calloc(local_M + 2, sizeof(double));
    double *u_curr = (double*)calloc(local_M + 2, sizeof(double));
    double *u_next = (double*)calloc(local_M + 2, sizeof(double));

    // Инициализация
    for (int i = 0; i < local_M; ++i) {
        double x = (start_idx + i) * H;
        u_prev[i + 1] = exp(-50.0 * (x - 0.3) * (x - 0.3));
    }

    int left = (rank > 0) ? rank - 1 : MPI_PROC_NULL;
    int right = (rank < size - 1) ? rank + 1 : MPI_PROC_NULL;

    //НАЧАЛО ЗАМЕРА ВРЕМЕНИ
    MPI_Barrier(MPI_COMM_WORLD); // Синхронизируем все процессы перед стартом
    double start_t = MPI_Wtime();

    MPI_Sendrecv(&u_prev[1], 1, MPI_DOUBLE, left, 0, &u_prev[local_M + 1], 1, MPI_DOUBLE, right, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    MPI_Sendrecv(&u_prev[local_M], 1, MPI_DOUBLE, right, 1, &u_prev[0], 1, MPI_DOUBLE, left, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    for (int i = 1; i <= local_M; ++i) {
        if ((rank == 0 && i == 1) || (rank == size - 1 && i == local_M)) {
            u_curr[i] = 0.0;
        } else {
            u_curr[i] = u_prev[i] - 0.5 * (A * TAU / H) * (u_prev[i + 1] - u_prev[i - 1]);
        }
    }


    for (int k = 1; k < K; ++k) {
        MPI_Sendrecv(&u_curr[1], 1, MPI_DOUBLE, left, 0, &u_curr[local_M + 1], 1, MPI_DOUBLE, right, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Sendrecv(&u_curr[local_M], 1, MPI_DOUBLE, right, 1, &u_curr[0], 1, MPI_DOUBLE, left, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        for (int i = 1; i <= local_M; ++i) {
            if ((rank == 0 && i == 1) || (rank == size - 1 && i == local_M)) {
                u_next[i] = 0.0;
            } else {
                u_next[i] = u_prev[i] - (A * TAU / H) * (u_curr[i + 1] - u_curr[i - 1]);
            }
        }

        for (int i = 1; i <= local_M; ++i) {
            u_prev[i] = u_curr[i];
            u_curr[i] = u_next[i];
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double end_t = MPI_Wtime();

    if (rank == 0) {
        printf("EXEC_TIME: %f\n", end_t - start_t);
        
    }

    free(u_prev); free(u_curr); free(u_next);
    MPI_Finalize();
    return 0;
}