#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "request.h"
#include "utils.h"

// ================= QUEUE OPERATIONS =================

RequestQueue* createQueue(int max_capacity) {
    RequestQueue* q = (RequestQueue*)malloc(sizeof(RequestQueue));
    if (!q) {
        sysLog(LOG_ERROR, "Memory allocation failed for RequestQueue");
        return NULL;
    }
    q->front = NULL;
    q->rear = NULL;
    q->size = 0;
    q->max_capacity = max_capacity;
    sysLog(LOG_DEBUG, "Queue created with capacity %d", max_capacity);
    return q;
}

bool isQueueEmpty(RequestQueue* q) {
    return (q->size == 0);
}

bool isQueueFull(RequestQueue* q) {
    if (q->max_capacity <= 0) return false; // 0 means unlimited
    return (q->size >= q->max_capacity);
}

bool enqueue(RequestQueue* q, Request* req) {
    if (isQueueFull(q)) {
        sysLog(LOG_WARN, "Queue overflow! Request ID %d dropped.", req->id);
        req->state = REQ_DROPPED;
        return false;
    }

    QueueNode* newNode = (QueueNode*)malloc(sizeof(QueueNode));
    if (!newNode) return false;
    
    newNode->request = req;
    newNode->next = NULL;

    if (isQueueEmpty(q)) {
        q->front = newNode;
        q->rear = newNode;
    } else {
        q->rear->next = newNode;
        q->rear = newNode;
    }
    q->size++;
    return true;
}

Request* dequeue(RequestQueue* q) {
    if (isQueueEmpty(q)) return NULL;

    QueueNode* temp = q->front;
    Request* req = temp->request;

    q->front = q->front->next;
    if (q->front == NULL) {
        q->rear = NULL;
    }

    free(temp);
    q->size--;
    return req;
}

void destroyQueue(RequestQueue* q) {
    if (!q) return;
    while (!isQueueEmpty(q)) {
        Request* req = dequeue(q);
        if (req) free(req); // Giải phóng memory của từng request
    }
    free(q);
    sysLog(LOG_DEBUG, "Queue memory freed successfully");
}

// ================= REQUEST BUSINESS LOGIC =================

Request* createRequest(int id, int arr_time, int proc_time) {
    Request* req = (Request*)malloc(sizeof(Request));
    if (!req) return NULL;

    req->id = id;
    req->arrival_time = arr_time;
    req->processing_time = proc_time;
    req->remaining_time = proc_time;
    req->start_time = -1;
    req->completion_time = -1;
    req->wait_time = 0;
    req->turnaround_time = 0;
    req->assigned_server_id = -1;
    req->state = REQ_PENDING;

    return req;
}

int loadRequestsFromFile(RequestQueue* main_queue, const char* filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        sysLog(LOG_ERROR, "Failed to open requests file: %s", filename);
        return -1;
    }

    int id, arr, proc;
    int count = 0;
    
    while (fscanf(file, "%d %d %d", &id, &arr, &proc) == 3) {
        // Validation: Limit constraints
        if (arr > 50) arr = 50;
        if (proc > 50) proc = 50;

        Request* req = createRequest(id, arr, proc);
        if (req) {
            enqueue(main_queue, req);
            count++;
            sysLog(LOG_INFO, "Loaded Request ID: %d, Arr: %d, Proc: %d", id, arr, proc);
        }
    }
    fclose(file);
    sysLog(LOG_INFO, "Total %d requests loaded from file.", count);
    return count;
}

int generateRandomRequests(RequestQueue* main_queue, int num) {
    srand(time(NULL));
    int count = 0;
    
    // Tìm ID lớn nhất hiện tại để không bị trùng nếu tạo nhiều lần
    int start_id = main_queue->size > 0 ? main_queue->rear->request->id + 1 : 1;

    for (int i = 0; i < num; i++) {
        int arr = rand() % 51;        // 0 to 50
        int proc = (rand() % 50) + 1; // 1 to 50

        Request* req = createRequest(start_id + i, arr, proc);
        if (req) {
            enqueue(main_queue, req);
            count++;
        }
    }
    sysLog(LOG_INFO, "Generated %d random requests.", count);
    return count;
}