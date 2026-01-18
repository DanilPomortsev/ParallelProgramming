#include "mpi.h"
#include "stdio.h"
#include <cstring>
#include <unistd.h>

#define MESSAGE_COUNT 10000000
#define MESSAGE_SIZE 1000
#define COMPUTE_TIME_US 5000000

using namespace std;

int main(int argc, char *argv[]) {
    int pid, size, tag = 0;

    // Выделение памяти для сообщения
    char* message = new char[MESSAGE_SIZE];

    // Инициализация сообщения
    for (int i = 0; i < MESSAGE_SIZE; ++i)
        message[i] = (char)48;

    MPI_Status status;
    MPI_Init(&argc, &argv);

    MPI_Comm_rank(MPI_COMM_WORLD, &pid);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double time_start = MPI_Wtime();

    // Эмуляция вычислений
    usleep(COMPUTE_TIME_US/size);

    for (int k = 0; k < MESSAGE_COUNT; ++k) {
        int pid_send = (pid + 1) % size;
        MPI_Send(message, MESSAGE_SIZE, MPI_CHAR, pid_send, tag, MPI_COMM_WORLD);

        pid_send = (size + pid - 1) % size;
        MPI_Recv(message, MESSAGE_SIZE, MPI_CHAR, pid_send, tag, MPI_COMM_WORLD, &status);
    }

    double time_end = MPI_Wtime() - time_start;

    if (pid == 0) {
        printf("message_count,compute_time,thread_num,time\n");
        printf("%d,%d,%d,%f\n", MESSAGE_COUNT, COMPUTE_TIME_US, size, time_end);
    }

    delete[] message;
    MPI_Finalize();

    return 0;
}