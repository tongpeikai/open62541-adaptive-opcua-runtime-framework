#include <open62541/adaptive_runtime.h>
/* Reliability counters are intentionally plain fields: lifecycle hooks in the
 * native subscription implementation classify transitions without allocation. */
void UA_AdaptiveRuntime_reliabilityNote(UA_AdaptiveReliability *r, uint32_t kind) {
    if(kind == 0) r->notifications++;
    else if(kind == 1) r->dropped++;
    else if(kind == 2) r->reconnects++;
    else if(kind == 3) r->expirations++;
    else r->retransmits++;
}
