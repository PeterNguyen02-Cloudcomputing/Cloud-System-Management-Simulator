#ifndef SERVER_H
#define SERVER_H

#include <stdbool.h>
#include "request.h"

// Trạng thái của Server
typedef enum {
    SRV_OFFLINE,
    SRV_IDLE,
    SRV_BUSY,
    SRV_OVERLOADED // Dành cho khả năng mở rộng sau này
} ServerState;

typedef struct {
    int id;
    ServerState state;
    Request* current_request;
    int total_processed;   // Số lượng request đã hoàn thành
    int total_active_time; // Tổng thời gian bận rộn (để tính hiệu suất server)
} Server;

// Khởi tạo mảng Server động
Server* createServers(int num);

// Giải phóng bộ nhớ
void destroyServers(Server* srvs);

// Thuật toán Load Balancer: Tìm server IDLE có total_processed thấp nhất
int findBestServer(Server* srvs, int num_servers);

// Request to Server
bool assignRequestToServer(Server* srv, Request* req, int current_time);

// Server processes request in real time
void processServerTick(Server* srv, int current_time, int* completed_count, RequestQueue* completed_queue);

#endif