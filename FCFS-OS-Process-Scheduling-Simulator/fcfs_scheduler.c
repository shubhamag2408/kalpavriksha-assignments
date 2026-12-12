#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#define sleep(x) Sleep((x) * 1000)
#else
#include <unistd.h>
#endif

#define HASH_SIZE 1000
#define MAX_PROCESSES 1000

typedef enum
{
    READY,
    RUNNING,
    WAITING,
    TERMINATED
} ProcessState;

typedef struct PCB
{
    int pid;
    char name[50];

    int burstTime;
    int ioStartTime;
    int ioDuration;

    int executedTime;
    int remainingIO;

    int completionTime;
    int turnaroundTime;
    int waitingTime;

    ProcessState state;

    struct PCB *hashNext;
} PCB;

typedef struct QueueNode
{
    PCB *process;
    struct QueueNode *next;
} QueueNode;

typedef struct Queue
{
    QueueNode *front;
    QueueNode *rear;
} Queue;

typedef struct KillEvent
{
    int pid;
    int killTime;
} KillEvent;

typedef struct HashMap
{
    PCB *buckets[HASH_SIZE];
} HashMap;


/* Queue Functions */

void enqueue(Queue *queue, PCB *process)
{
    QueueNode *newNode = malloc(sizeof(QueueNode));

    newNode->process = process;
    newNode->next = NULL;

    if (queue->rear == NULL)
    {
        queue->front = newNode;
        queue->rear = newNode;
    }
    else
    {
        queue->rear->next = newNode;
        queue->rear = newNode;
    }
}

PCB *dequeue(Queue *queue)
{
    if (queue->front == NULL)
        return NULL;

    QueueNode *temp = queue->front;
    PCB *process = temp->process;

    queue->front = queue->front->next;

    if (queue->front == NULL)
        queue->rear = NULL;

    free(temp);

    return process;
}

void removeFromQueue(Queue *queue, PCB *process)
{
    QueueNode *current = queue->front;
    QueueNode *previous = NULL;

    while (current != NULL)
    {
        if (current->process == process)
        {
            if (previous == NULL)
                queue->front = current->next;
            else
                previous->next = current->next;

            if (current == queue->rear)
                queue->rear = previous;

            free(current);
            return;
        }

        previous = current;
        current = current->next;
    }
}


/* HashMap Functions */

int hashFunction(int pid)
{
    return pid % HASH_SIZE;
}

void insertIntoHashMap(HashMap *map, PCB *process)
{
    int index = hashFunction(process->pid);

    process->hashNext = map->buckets[index];
    map->buckets[index] = process;
}

PCB *searchInHashMap(HashMap *map, int pid)
{
    int index = hashFunction(pid);

    PCB *current = map->buckets[index];

    while (current != NULL)
    {
        if (current->pid == pid)
            return current;

        current = current->hashNext;
    }

    return NULL;
}


/* Kill Process */

void killProcess(
    HashMap *map,
    Queue *readyQueue,
    Queue *waitingQueue,
    Queue *terminatedQueue,
    PCB **runningProcess,
    int pid,
    int killTime)
{
    PCB *process = searchInHashMap(map, pid);

    if (process == NULL || process->state == TERMINATED)
        return;

    removeFromQueue(readyQueue, process);
    removeFromQueue(waitingQueue, process);

    if (*runningProcess == process)
        *runningProcess = NULL;

    process->state = TERMINATED;
    process->completionTime = killTime;

    enqueue(terminatedQueue, process);
}


/* Update all I/O operations in parallel */

void updateIO(Queue *waitingQueue, Queue *readyQueue)
{
    int count = 0;
    QueueNode *current = waitingQueue->front;

    while (current != NULL)
    {
        count++;
        current = current->next;
    }

    while (count > 0)
    {
        PCB *process = dequeue(waitingQueue);

        process->remainingIO--;

        if (process->remainingIO == 0)
        {
            process->state = READY;
            enqueue(readyQueue, process);
        }
        else
        {
            enqueue(waitingQueue, process);
        }

        count--;
    }
}


/* Check whether all processes have terminated */

int allProcessesTerminated(PCB *processes[], int processCount)
{
    int i;

    for (i = 0; i < processCount; i++)
    {
        if (processes[i]->state != TERMINATED)
            return 0;
    }

    return 1;
}


/* Main Function */

int main()
{
    Queue readyQueue = {NULL, NULL};
    Queue waitingQueue = {NULL, NULL};
    Queue terminatedQueue = {NULL, NULL};

    HashMap pcbHashMap = {0};

    PCB *processes[MAX_PROCESSES];
    KillEvent killEvents[MAX_PROCESSES];

    int processCount = 0;
    int killEventCount = 0;

    int currentTime = 0;

    char input[50];

    /*
       Read all process details and kill events first.
       Input ends when EOF is entered.
    */

    while (scanf("%49s", input) == 1)
    {
        if (strcmp(input, "KILL") == 0 ||
            strcmp(input, "kill") == 0)
        {
            scanf("%d %d",
                  &killEvents[killEventCount].pid,
                  &killEvents[killEventCount].killTime);

            killEventCount++;
        }
        else
        {
            PCB *process = malloc(sizeof(PCB));

            strcpy(process->name, input);

            scanf("%d %d %d %d",
                  &process->pid,
                  &process->burstTime,
                  &process->ioStartTime,
                  &process->ioDuration);

            process->executedTime = 0;
            process->remainingIO = 0;

            process->completionTime = 0;
            process->turnaroundTime = 0;
            process->waitingTime = 0;

            process->state = READY;
            process->hashNext = NULL;

            processes[processCount] = process;
            processCount++;

            insertIntoHashMap(&pcbHashMap, process);

            enqueue(&readyQueue, process);
        }
    }

    PCB *runningProcess = NULL;

    /*
       Start the FCFS scheduling simulation.
    */

    while (!allProcessesTerminated(processes, processCount))
    {
        int i;

        /* Apply kill events at the start of the current tick */

        for (i = 0; i < killEventCount; i++)
        {
            if (killEvents[i].killTime == currentTime)
            {
                killProcess(
                    &pcbHashMap,
                    &readyQueue,
                    &waitingQueue,
                    &terminatedQueue,
                    &runningProcess,
                    killEvents[i].pid,
                    currentTime);
            }
        }

        if (allProcessesTerminated(processes, processCount))
            break;

        /* Select the next process using FCFS */

        if (runningProcess == NULL)
        {
            runningProcess = dequeue(&readyQueue);

            if (runningProcess != NULL)
                runningProcess->state = RUNNING;
        }

        PCB *blockedProcess = NULL;

        /* Execute one CPU tick */

        if (runningProcess != NULL)
        {
            runningProcess->executedTime++;

            /*
               Check whether the process reaches
               its I/O start time.
            */

            if (runningProcess->ioStartTime > 0 &&
                runningProcess->executedTime ==
                    runningProcess->ioStartTime &&
                runningProcess->ioDuration > 0)
            {
                runningProcess->remainingIO =
                    runningProcess->ioDuration;

                runningProcess->state = WAITING;

                blockedProcess = runningProcess;
                runningProcess = NULL;
            }
            else if (runningProcess->executedTime >=
                     runningProcess->burstTime)
            {
                runningProcess->state = TERMINATED;

                runningProcess->completionTime =
                    currentTime + 1;

                enqueue(&terminatedQueue, runningProcess);

                runningProcess = NULL;
            }
        }

        /*
           One time unit passes.
           All existing I/O operations progress in parallel.
        */

        sleep(1);

        updateIO(&waitingQueue, &readyQueue);

        /*
           I/O begins at the end of the current tick.
           Therefore, newly blocked process is added
           after updating the existing I/O operations.
        */

        if (blockedProcess != NULL)
        {
            enqueue(&waitingQueue, blockedProcess);
        }

        currentTime++;
    }

    /*
       Calculate turnaround and waiting times.
    */

    int i;

    for (i = 0; i < processCount; i++)
    {
        PCB *process = processes[i];

        process->turnaroundTime =
            process->completionTime;

        process->waitingTime =
            process->turnaroundTime - process->burstTime;
    }

    /*
       Display the final output.
    */

    int hasKillEvents = (killEventCount > 0);

    if (hasKillEvents)
    {
        printf("\n");
        printf("%-8s %-15s %-10s %-10s %-15s %-15s %-10s\n",
               "PID",
               "Name",
               "CPU",
               "IO",
               "Status",
               "Turnaround",
               "Waiting");
    }
    else
    {
        printf("\n");
        printf("%-8s %-15s %-10s %-10s %-15s %-10s\n",
               "PID",
               "Name",
               "CPU",
               "IO",
               "Turnaround",
               "Waiting");
    }

    while (terminatedQueue.front != NULL)
    {
        PCB *process = dequeue(&terminatedQueue);

        int ioTime = 0;

        if (process->ioStartTime > 0)
            ioTime = process->ioDuration;

        if (hasKillEvents)
        {
            if (process->executedTime < process->burstTime)
            {
                printf("%-8d %-15s %-10d %-10d %-15s %-15s %-10s\n",
                       process->pid,
                       process->name,
                       process->burstTime,
                       ioTime,
                       "KILLED",
                       "-",
                       "-");

                printf("KILLED at %d\n", process->completionTime);
            }
            else
            {
                printf("%-8d %-15s %-10d %-10d %-15s %-15d %-10d\n",
                       process->pid,
                       process->name,
                       process->burstTime,
                       ioTime,
                       "OK",
                       process->turnaroundTime,
                       process->waitingTime);
            }
        }
        else
        {
            printf("%-8d %-15s %-10d %-10d %-15d %-10d\n",
                   process->pid,
                   process->name,
                   process->burstTime,
                   ioTime,
                   process->turnaroundTime,
                   process->waitingTime);
        }
    }

    return 0;
}