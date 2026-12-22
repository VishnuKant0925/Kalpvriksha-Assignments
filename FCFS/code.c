#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CAPACITY 100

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
    ProcessState state;

    int burst_time;
    int io_start_time;
    int io_duration;

    int executed_time;
    int io_remaining;
    int io_started;

    int completion_time;
    int killed;
    int input_order;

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

typedef struct HashMapNode
{
    int pid;
    PCB *process;
    struct HashMapNode *next;
} HashMapNode;

typedef struct HashMap
{
    HashMapNode **buckets;
    int capacity;
} HashMap;

typedef struct KillEvent
{
    int pid;
    int kill_time;
    struct KillEvent *next;
} KillEvent;

Queue *readyQueue;
Queue *waitingQueue;
Queue *terminatedQueue;

HashMap *processMap;

KillEvent *killHead = NULL;

PCB *runningProcess = NULL;

int systemTime = 0;
int totalProcesses = 0;

Queue *createQueue()
{
    Queue *newQueue = malloc(sizeof(Queue));

    if (newQueue == NULL)
    {
        printf("Memory allocation failed\n");
        return NULL;
    }

    newQueue->front = NULL;
    newQueue->rear = NULL;

    return newQueue;
}

QueueNode *createNode(PCB *process)
{
    QueueNode *newNode = malloc(sizeof(QueueNode));

    if (newNode == NULL)
    {
        printf("Memory allocation failed\n");
        return NULL;
    }

    newNode->process = process;
    newNode->next = NULL;

    return newNode;
}

void enqueue(Queue *queue, PCB *process)
{
    if (queue == NULL || process == NULL)
        return;

    QueueNode *newNode = createNode(process);

    if (newNode == NULL)
        exit(EXIT_FAILURE);

    if (queue->front == NULL)
    {
        queue->front = newNode;
        queue->rear = newNode;
        return;
    }

    queue->rear->next = newNode;
    queue->rear = newNode;
}

PCB *dequeue(Queue *queue)
{
    if (queue == NULL || queue->front == NULL)
    {
        return NULL;
    }

    PCB *process = queue->front->process;

    QueueNode *del = queue->front;

    queue->front = queue->front->next;

    if (queue->front == NULL)
    {
        queue->rear = NULL;
    }

    free(del);

    return process;
}

void removeProcess(Queue *queue, PCB *process)
{
    if (queue == NULL || process == NULL)
        return;

    QueueNode *curr = queue->front;
    QueueNode *prev = NULL;

    while (curr != NULL)
    {

        if (curr->process == process)
        {

            if (prev == NULL)
            {
                queue->front = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }

            if (curr == queue->rear)
            {
                queue->rear = prev;
            }

            free(curr);
            return;
        }

        prev = curr;
        curr = curr->next;
    }
}

HashMap *createHashMap(){
    HashMap *map = malloc(sizeof(HashMap));

    if (map == NULL)
        return NULL;

    map->capacity = CAPACITY;

    map->buckets = calloc(map->capacity,sizeof(HashMapNode *));

    if (map->buckets == NULL)
    {
        free(map);
        return NULL;
    }

    return map;
}

int hashFunction(int pid)
{
    int capacity = processMap->capacity;

    return ((pid % capacity) + capacity) % capacity;
}

PCB *getProcess(int pid){
    int idx = hashFunction(pid);

    HashMapNode *temp = processMap->buckets[idx];

    while (temp != NULL)
    {

        if (temp->pid == pid)
        {
            return temp->process;
        }

        temp = temp->next;
    }

    return NULL;
}

void putProcess(PCB *process){
    int idx = hashFunction(process->pid);

    HashMapNode *newNode = malloc(sizeof(HashMapNode));

    if (newNode == NULL)
    {
        printf("Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    newNode->pid = process->pid;
    newNode->process = process;

    newNode->next = processMap->buckets[idx];

    processMap->buckets[idx] = newNode;
}

PCB *createProcess(char *name, int pid, int burst_time,int io_start_time, int io_duration)
{

    PCB *process = malloc(sizeof(PCB));

    if (process == NULL){
        printf("Memory allocation failed\n");
        return NULL;
    }

    process->pid = pid;
    strcpy(process->name, name);

    process->state = READY;

    process->burst_time = burst_time;
    process->io_start_time = io_start_time;
    process->io_duration = io_duration;

    process->executed_time = 0;
    process->io_remaining = 0;
    process->io_started = 0;

    process->completion_time = 0;
    process->killed = 0;

    process->input_order = totalProcesses++;

    return process;
}

void addKillEvent(int pid, int kill_time)
{

    KillEvent *newEvent = malloc(sizeof(KillEvent));

    if (newEvent == NULL)
    {
        printf("Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    newEvent->pid = pid;
    newEvent->kill_time = kill_time;
    newEvent->next = NULL;

    if (killHead == NULL ||
        kill_time < killHead->kill_time)
    {

        newEvent->next = killHead;
        killHead = newEvent;

        return;
    }

    KillEvent *temp = killHead;

    while (temp->next != NULL &&
           temp->next->kill_time <= kill_time)
    {

        temp = temp->next;
    }

    newEvent->next = temp->next;
    temp->next = newEvent;
}

void terminateProcess(PCB *process, int killed)
{

    if (process == NULL ||
        process->state == TERMINATED)
        return;

    if (process->state == READY)
    {
        removeProcess(readyQueue, process);
    }
    else if (process->state == WAITING)
    {
        removeProcess(waitingQueue, process);
    }
    else if (process->state == RUNNING)
    {
        runningProcess = NULL;
    }

    process->state = TERMINATED;
    process->completion_time = systemTime;
    process->killed = killed;

    enqueue(terminatedQueue, process);
}

void handleKillEvents()
{

    while (killHead != NULL &&
           killHead->kill_time <= systemTime)
    {

        KillEvent *event = killHead;

        PCB *process = getProcess(event->pid);

        if (process != NULL &&
            process->state != TERMINATED)
        {

            terminateProcess(process, 1);
        }

        killHead = killHead->next;

        free(event);
    }
}

void updateWaitingQueue()
{

    QueueNode *curr = waitingQueue->front;
    QueueNode *prev = NULL;

    while (curr != NULL)
    {

        PCB *process = curr->process;

        process->io_remaining--;

        if (process->io_remaining == 0)
        {

            QueueNode *del = curr;

            if (prev == NULL)
            {
                waitingQueue->front = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }

            if (curr == waitingQueue->rear)
            {
                waitingQueue->rear = prev;
            }

            curr = curr->next;

            free(del);

            process->state = READY;

            enqueue(readyQueue, process);
        }
        else
        {
            prev = curr;
            curr = curr->next;
        }
    }
}

void scheduleProcess()
{

    if (runningProcess != NULL)
        return;

    runningProcess = dequeue(readyQueue);

    if (runningProcess != NULL)
    {
        runningProcess->state = RUNNING;
    }
}

void runScheduler()
{

    while (runningProcess != NULL ||readyQueue->front != NULL ||waitingQueue->front != NULL)
    {

        handleKillEvents();

        scheduleProcess();

        if (runningProcess == NULL && readyQueue->front == NULL &&waitingQueue->front == NULL) break;

        if (runningProcess != NULL)  runningProcess->executed_time++;

        sleep(1);

        systemTime++;

        updateWaitingQueue();

        if (runningProcess != NULL){

            if (runningProcess->executed_time == runningProcess->burst_time)
            {
                terminateProcess(runningProcess, 0);
            }

            else if (runningProcess->io_started == 0 &&
                     runningProcess->io_duration > 0 &&
                     runningProcess->executed_time ==
                         runningProcess->io_start_time)
            {

                runningProcess->io_started = 1;

                runningProcess->io_remaining =
                    runningProcess->io_duration;

                runningProcess->state = WAITING;

                enqueue(waitingQueue, runningProcess);

                runningProcess = NULL;
            }
        }
    }
}

void takeInput()
{

    int n;
    int pid;
    int burst_time;

    char name[50];
    char ioStart[20];
    char ioDuration[20];

    printf("Enter number of processes: ");

    if (scanf("%d", &n) != 1 || n < 0)
    {
        exit(EXIT_FAILURE);
    }

    printf("Enter process details:\n");

    for (int i = 0; i < n; i++)
    {

        if (scanf("%49s %d %d %19s %19s",name,&pid,&burst_time,ioStart,ioDuration) != 5){

            exit(EXIT_FAILURE);
        }

        int io_start_time = atoi(ioStart);
        int io_duration = atoi(ioDuration);

        if (getProcess(pid) != NULL)
        {
            printf("PID already exists\n");
            i--;
            continue;
        }

        if (burst_time <= 0 ||
            io_start_time < 0 ||
            io_duration < 0 ||
            (io_duration > 0 &&
             (io_start_time == 0 ||
              io_start_time >= burst_time)))
        {

            printf("Invalid process timing\n");
            i--;
            continue;
        }

        PCB *process = createProcess(
            name,
            pid,
            burst_time,
            io_start_time,
            io_duration);

        if (process == NULL)
            exit(EXIT_FAILURE);

        putProcess(process);

        enqueue(readyQueue, process);
    }

    int k;
    int kill_time;
    char command[10];

    printf("Enter number of kill events: ");

    if (scanf("%d", &k) != 1 || k < 0)
    {
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < k; i++)
    {

        if (scanf("%9s %d %d",
                  command, &pid, &kill_time) != 3)
        {

            exit(EXIT_FAILURE);
        }

        if ((strcmp(command, "KILL") == 0 ||
             strcmp(command, "kill") == 0) &&
            kill_time >= 0)
        {

            addKillEvent(pid, kill_time);
        }
    }
}

void displayStatistics()
{

    if (totalProcesses == 0)
        return;

    PCB **processes = malloc(totalProcesses * sizeof(PCB *));

    if (processes == NULL)
    {
        printf("Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    int hasKilled = 0;

    while (terminatedQueue->front != NULL)
    {

        PCB *process = dequeue(terminatedQueue);

        processes[process->input_order] = process;

        if (process->killed)
        {
            hasKilled = 1;
        }
    }

    printf("\n");

    if (hasKilled)
    {
        printf("PID Name CPU IO Status Turnaround Waiting\n");
    }
    else
    {
        printf("PID Name CPU IO Turnaround Waiting\n");
    }

    for (int i = 0; i < totalProcesses; i++)
    {

        PCB *process = processes[i];

        printf("%d %s %d %d ",
               process->pid,
               process->name,
               process->burst_time,
               process->io_duration);

        if (process->killed){

            printf("KILLED at %d - -\n",process->completion_time);
        }
        else
        {

            int turnaround = process->completion_time;

            int waiting = turnaround - process->burst_time;

            if (hasKilled)
            {
                printf("OK ");
            }

            printf("%d %d\n", turnaround, waiting);
        }
    }

    free(processes);
}
int main(){

    readyQueue = createQueue();
    waitingQueue = createQueue();
    terminatedQueue = createQueue();
    processMap = createHashMap();

    if (readyQueue == NULL ||waitingQueue == NULL ||terminatedQueue == NULL ||processMap == NULL){

        printf("Initialization failed\n");

        if (processMap != NULL){
            free(processMap->buckets);
            free(processMap);
        }

        return 1;
    }

    takeInput();
    runScheduler();
    displayStatistics();
    return 0;
}