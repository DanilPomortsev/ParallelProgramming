#include "mpi.h"
#include "stdio.h"
#include <cstring>
#define MESSAGE_COUNT 1000
#define MESSAGE_SIZE 5000
using namespace std;

int main (int argc, char *argv[]) {
    int pid, size, tag = 0;
    char message[MESSAGE_SIZE];

    for (int i = 0; i < MESSAGE_SIZE; ++i)
        message[i] = (char) 48;

    MPI_Status status;
    MPI_Init(&argc, &argv);

    MPI_Comm_rank(MPI_COMM_WORLD, &pid);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double time_start = MPI_Wtime();
    for (int k = 0; k < MESSAGE_COUNT; ++k) {


        int pid_send = (pid + 1) % size;
        MPI_Send(message, MESSAGE_SIZE, MPI_CHAR, pid_send, tag, MPI_COMM_WORLD);
        pid_send = (size + pid - 1) % size;

        MPI_Recv(&message, MESSAGE_SIZE, MPI_CHAR, pid_send, tag, MPI_COMM_WORLD, &status);
    }
    double time_end = MPI_Wtime() - time_start;

    if (pid == 0) {
        printf("message_count,message_size,time\n");
        printf("%d,%d,%f\n", MESSAGE_COUNT, MESSAGE_SIZE, time_end);
    }

    MPI_Finalize();

    return 0;
}
