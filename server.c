#include <stdio.h>
#include <stdlib.h>
#include "server.h"
#include "utils.h"

Server* createServers(int num) {
    if (num <= 0) return NULL;
    
    Server* srvs = (Server*)malloc(num * sizeof(Server));
    if (!srvs) {
        sysLog(LOG_ERROR, "Memory allocation failed for Servers");
        return NULL;
    }

    for (int i = 0; i < num; i++) {
        srvs[i].id = i + 1;
        srvs[i].state = SRV_IDLE;
        srvs[i].current_request = NULL;
        srvs[i].total_processed = 0;
        srvs[i].total_active_time = 0;
    }
    
    sysLog(LOG_INFO, "Initialized %d servers successfully.", num);
    return srvs;
}

void destroyServers(Server* srvs) {
    if (srvs) {
        free(srvs);
        sysLog(LOG_DEBUG, "Servers memory freed.");
    }
}

int findBestServer(Server* srvs, int num_servers) {
    int best_idx = -1;
    int min_processed = 9999999;

    for (int i = 0; i < num_servers; i++) {
        if (srvs[i].state == SRV_IDLE) {
            if (srvs[i].total_processed < min_processed) {
                min_processed = srvs[i].total_processed;
                best_idx = i;
            }
        }
    }
    return best_idx;
}

bool assignRequestToServer(Server* srv, Request* req, int current_time) {
    if (srv->state != SRV_IDLE || req == NULL) return false;

    srv->state = SRV_BUSY;
    srv->current_request = req;
    
    req->state = REQ_RUNNING;
    req->start_time = current_time;
    req->wait_time = current_time - req->arrival_time;
    req->assigned_server_id = srv->id;

    sysLog(LOG_INFO, "Assigned Request %d to Server %d (Wait time: %d)", req->id, srv->id, req->wait_time);
    return true;
}

void processServerTick(Server* srv, int current_time, int* completed_count, RequestQueue* completed_queue) {
    if (srv->state == SRV_BUSY && srv->current_request != NULL) {
        srv->total_active_time++;
        srv->current_request->remaining_time--;

        // Kiểm tra xem request đã xong chưa
        if (srv->current_request->remaining_time <= 0) {
            Request* req = srv->current_request;
            
            req->state = REQ_COMPLETED;
            req->completion_time = current_time;
            req->turnaround_time = current_time - req->arrival_time;
            
            srv->total_processed++;
            srv->state = SRV_IDLE;
            srv->current_request = NULL;
            
            (*completed_count)++;
            enqueue(completed_queue, req); // Đưa vào hàng đợi đã hoàn thành để thống kê

            sysLog(LOG_INFO, "Server %d COMPLETED Request %d (Turnaround: %d)", srv->id, req->id, req->turnaround_time);
        }
    }
}