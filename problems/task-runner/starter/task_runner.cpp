#include "task_runner.h"

TaskRunner::TaskRunner(std::size_t workers) {
    (void)workers;
}

TaskRunner::~TaskRunner() {}

void TaskRunner::post(std::function<void()> task) {
    (void)task;
}

void TaskRunner::wait_idle() {}
