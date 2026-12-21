#include <open62541/adaptive_runtime.h>
uint32_t UA_AdaptiveRuntime_nextFair(UA_AdaptiveFairnessScheduler *s) {
    if(!s->participants) return 0;
    uint32_t participants = s->participants > 16 ? 16 : s->participants;
    uint32_t n = s->cursor++ % participants;
    s->dispatches[n]++;
    for(uint32_t i = 0; i < participants; i++)
        s->wait[i]++;
    s->wait[n] = 0;
    uint32_t current_max_wait = 0;
    for(uint32_t i = 0; i < participants; i++)
        if(s->wait[i] > current_max_wait) current_max_wait = s->wait[i];
    if(current_max_wait > s->max_wait) s->max_wait = current_max_wait;
    s->dispatched++; return n;
}
