#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>

#define TOTAL_BYTES (100 * 1024 * 1024) // 100 МБ
#define BUFFER_SIZE (1024 * 1024)          // 1024 КБ порция

/*код для замеравремени коммуникации через pipe.
По результатам, когда размер буфера маленький, по выремени выигрывает pipe, а когда размер буфера становитс
большим то выигрывает разделенная память*/
double calculate_time(struct timeval *start, struct timeval *end) {
    return (end->tv_sec - start->tv_sec) + 
           (end->tv_usec - start->tv_usec) / 1000000.0;
}

int main() {
    int pipefd[2];
    char *buffer = malloc(BUFFER_SIZE);
    if (!buffer) {
        perror("malloc");
        return 1;
    }

    if (pipe(pipefd) == -1) {
        perror("pipe");
        free(buffer);
        return 1;
    }

    struct timeval start, end;
    gettimeofday(&start, NULL);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        //  Дочерний процесс: Получатель 
        close(pipefd[1]); // Закрываем ненужный конец на запись
        
        size_t total_received = 0;
        ssize_t bytes_read;
        
        while (total_received < TOTAL_BYTES) {
            bytes_read = read(pipefd[0], buffer, BUFFER_SIZE);
            if (bytes_read <= 0) break;
            total_received += bytes_read;
        }
        
        close(pipefd[0]);
        free(buffer);
        exit(0);
    } else {
        // Родительский процесс: Отправитель
        close(pipefd[0]); // Закрываем ненужный конец на чтение
        
        size_t total_sent = 0;
        ssize_t bytes_written;
        
        while (total_sent < TOTAL_BYTES) {
            bytes_written = write(pipefd[1], buffer, BUFFER_SIZE);
            if (bytes_written <= 0) break;
            total_sent += bytes_written;
        }
        
        close(pipefd[1]);
        wait(NULL); // Ждем завершения дочернего процесса
        
        gettimeofday(&end, NULL);
        double elapsed = calculate_time(&start, &end);
        
        printf("=== Pipe IPC Тест ===\n");
        printf("Передано данных: %d МБ\n", TOTAL_BYTES / (1024 * 1024));
        printf("Затраченное время: %.6f сек\n", elapsed);
        printf("Скорость: %.2f МБ/сек\n", (TOTAL_BYTES / (1024.0 * 1024.0)) / elapsed);
    }

    free(buffer);
    return 0;
}