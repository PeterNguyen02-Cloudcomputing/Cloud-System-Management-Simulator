#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // Để dùng usleep
#include "simulation.h"
#include "utils.h"

SimulationEngine* initSimulationEngine(int max_queue_capacity) {
    SimulationEngine* engine = (SimulationEngine*)malloc(sizeof(SimulationEngine));
    if (!engine) return NULL;

    engine->servers = NULL;
    engine->num_servers = 0;
    
    // Khởi tạo các hàng đợi
    engine->pending_queue = createQueue(max_queue_capacity);
    engine->waiting_queue = createQueue(max_queue_capacity);
    engine->completed_queue = createQueue(max_queue_capacity); // Unlimited cho completed nếu cần

    engine->current_time = 0;
    engine->total_requests = 0;
    engine->completed_requests = 0;
    engine->dropped_requests = 0;

    return engine;
}

void destroySimulationEngine(SimulationEngine* engine) {
    if (!engine) return;
    
    if (engine->servers) destroyServers(engine->servers);
    destroyQueue(engine->pending_queue);
    destroyQueue(engine->waiting_queue);
    destroyQueue(engine->completed_queue);
    
    free(engine);
    sysLog(LOG_SYSTEM, "Simulation Engine destroyed successfully.");
}

void setServersForEngine(SimulationEngine* engine, int num_servers) {
    if (engine->servers) destroyServers(engine->servers);
    engine->servers = createServers(num_servers);
    engine->num_servers = num_servers;
}

void runSimulation(SimulationEngine* engine) {
    if (engine->num_servers == 0) {
        printWarning("Cannot run: No servers initialized.");
        return;
    }
    
    engine->total_requests = engine->pending_queue->size;
    if (engine->total_requests == 0) {
        printWarning("Cannot run: No pending requests in queue.");
        return;
    }

    clearScreen();
    printf(COLOR_GREEN ">>> STARTING CLOUD MANAGEMENT SIMULATION <<<\n" COLOR_RESET);
    sysLog(LOG_SYSTEM, "Simulation execution started.");

    // Điều kiện dừng: Khi hàng chờ hết và số lượng hoàn thành + dropped = tổng requests
    while (engine->completed_requests + engine->dropped_requests < engine->total_requests) {
        printf("\n" COLOR_CYAN "=== TICK: %d ===" COLOR_RESET "\n", engine->current_time);

        // 1. CHUYỂN REQUEST TỪ PENDING -> WAITING (Nếu đến giờ)
        int pending_size = engine->pending_queue->size;
        for (int i = 0; i < pending_size; i++) {
            Request* req = dequeue(engine->pending_queue);
            if (req) {
                if (req->arrival_time <= engine->current_time) {
                    if (!enqueue(engine->waiting_queue, req)) {
                        engine->dropped_requests++; // Queue tràn
                        free(req);
                    } else {
                        sysLog(LOG_DEBUG, "Request %d moved to waiting queue.", req->id);
                    }
                } else {
                    enqueue(engine->pending_queue, req); // Bỏ lại vào pending
                }
            }
        }

        // 2. CẬP NHẬT TRẠNG THÁI SERVER (Xử lý 1 tick thời gian)
        for (int i = 0; i < engine->num_servers; i++) {
            processServerTick(&engine->servers[i], engine->current_time, &engine->completed_requests, engine->completed_queue);
        }

        // 3. GÁN REQUEST CHO SERVER RẢNH TỪ WAITING QUEUE
        int wait_size = engine->waiting_queue->size;
        for (int i = 0; i < wait_size; i++) {
            int best_server_idx = findBestServer(engine->servers, engine->num_servers);
            if (best_server_idx != -1) {
                Request* reqToRun = dequeue(engine->waiting_queue);
                if (reqToRun) {
                    assignRequestToServer(&engine->servers[best_server_idx], reqToRun, engine->current_time);
                }
            } else {
                break; // Không còn server rảnh trong tick này
            }
        }

        // 4. HIỂN THỊ LOG REAL-TIME TRÊN CONSOLE
        for (int i = 0; i < engine->num_servers; i++) {
            if (engine->servers[i].state == SRV_BUSY) {
                printf(COLOR_YELLOW " [Server %d]" COLOR_RESET " BUSY -> Processing Req %d (%d ticks left)\n", 
                       engine->servers[i].id, 
                       engine->servers[i].current_request->id, 
                       engine->servers[i].current_request->remaining_time);
            } else {
                printf(COLOR_BLUE " [Server %d]" COLOR_RESET " IDLE\n", engine->servers[i].id);
            }
        }
        
        printf(" -> Waiting Queue: %d requests\n", engine->waiting_queue->size);
        printf(" -> Completed: %d / %d\n", engine->completed_requests, engine->total_requests);

        // Chờ 0.5s để dễ quan sát (Dùng usleep tính bằng micro giây)
        usleep(500000); 
        engine->current_time++;
    }

    printf(COLOR_GREEN "\n>>> SIMULATION COMPLETED AT TICK %d <<<\n" COLOR_RESET, engine->current_time);
    sysLog(LOG_SYSTEM, "Simulation execution finished at tick %d.", engine->current_time);
    pauseScreen();
}

void showDetailedStatistics(SimulationEngine* engine) {
    if (engine->current_time == 0) {
        printWarning("Simulation hasn't been run yet.");
        return;
    }

    long long total_wait = 0;
    long long total_turnaround = 0;
    int count = engine->completed_queue->size;

    // Duyệt qua queue completed để tính trung bình mà không rút khỏi queue
    QueueNode* current = engine->completed_queue->front;
    while (current != NULL) {
        total_wait += current->request->wait_time;
        total_turnaround += current->request->turnaround_time;
        current = current->next;
    }

    double avg_wait = count > 0 ? (double)total_wait / count : 0.0;
    double avg_ta = count > 0 ? (double)total_turnaround / count : 0.0;

    clearScreen();
    printf(COLOR_MAGENTA "\n======================================================\n");
    printf("              COMPREHENSIVE STATISTICS                \n");
    printf("======================================================\n" COLOR_RESET);
    
    printf(COLOR_YELLOW "[ GLOBAL METRICS ]\n" COLOR_RESET);
    printf("  - Total Runtime:             %d ticks\n", engine->current_time);
    printf("  - Total Requests Initiated:  %d\n", engine->total_requests);
    printf("  - Successfully Completed:    %d\n", engine->completed_requests);
    printf("  - Dropped Requests:          %d\n", engine->dropped_requests);
    printf("  - Average Waiting Time:      %.2f ticks\n", avg_wait);
    printf("  - Average Turnaround Time:   %.2f ticks\n", avg_ta);

    printf(COLOR_YELLOW "\n[ SERVER METRICS (LOAD BALANCING CHECK) ]\n" COLOR_RESET);
    for (int i = 0; i < engine->num_servers; i++) {
        Server* srv = &engine->servers[i];
        double utilization = (engine->current_time > 0) ? ((double)srv->total_active_time / engine->current_time) * 100 : 0.0;
        printf("  - Server %d: Handled %d requests | Active time: %d ticks | Utilization: %.2f%%\n", 
               srv->id, srv->total_processed, srv->total_active_time, utilization);
    }
    printf(COLOR_MAGENTA "======================================================\n" COLOR_RESET);

    // Lưu ra Report File
    FILE* report = fopen("simulation_report.txt", "w");
    if (report) {
        fprintf(report, "SIMULATION REPORT\n");
        fprintf(report, "Total Runtime: %d ticks\n", engine->current_time);
        fprintf(report, "Total Requests: %d | Completed: %d | Dropped: %d\n", engine->total_requests, engine->completed_requests, engine->dropped_requests);
        fprintf(report, "Avg Wait: %.2f | Avg Turnaround: %.2f\n\n", avg_wait, avg_ta);
        for (int i = 0; i < engine->num_servers; i++) {
            fprintf(report, "Server %d: %d requests, %.2f%% utilization\n", engine->servers[i].id, engine->servers[i].total_processed, 
                   (engine->current_time > 0) ? ((double)engine->servers[i].total_active_time / engine->current_time) * 100 : 0.0);
        }
        fclose(report);
        sysLog(LOG_INFO, "Statistics saved to simulation_report.txt");
    }
    
    pauseScreen();
}