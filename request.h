#ifndef REQUEST_H
#define REQUEST_H

#include <stdbool.h>

typedef enum {
    REQ_PENDING,
    REQ_RUNNING,
    REQ_COMPLETED,
    REQ_DROPPED
} RequestState;

// Cấu trúc cốt lõi của 1 Request
typedef struct Request {
    int id;
    int arrival_time;
    int processing_time;
    int remaining_time;
    int start_time;
    int completion_time;
    int wait_time;
    int turnaround_time;
    int assigned_server_id;
    RequestState state;
} Request;

// Node cho Linked List
typedef struct QueueNode {
    Request* request;
    struct QueueNode* next;
} QueueNode;

// Cấu trúc Hàng đợi (Queue)
typedef struct {
    QueueNode* front;
    QueueNode* rear;
    int size;
    int max_capacity;
} RequestQueue;

// --- Khai báo hàm quản lý Hàng đợi ---
RequestQueue* createQueue(int max_capacity);
bool enqueue(RequestQueue* q, Request* req);
Request* dequeue(RequestQueue* q);
bool isQueueEmpty(RequestQueue* q);
bool isQueueFull(RequestQueue* q);
void destroyQueue(RequestQueue* q);

// --- Khai báo hàm nghiệp vụ Request ---
Request* createRequest(int id, int arr_time, int proc_time);
int loadRequestsFromFile(RequestQueue* main_queue, const char* filename);
int generateRandomRequests(RequestQueue* main_queue, int num);

#endif