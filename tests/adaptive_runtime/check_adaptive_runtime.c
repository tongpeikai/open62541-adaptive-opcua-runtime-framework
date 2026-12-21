#include <open62541/server.h>
#include <open62541/client.h>
#include <open62541/client_highlevel.h>
#include <open62541/client_subscriptions.h>
#include <open62541/client_config_default.h>
#include <open62541/server_config_default.h>
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static volatile int stopServer;
static volatile int notifications;
static volatile int connectionRejected;
typedef struct { UA_NodeId node; } ClientJob;
static void onDataChange(UA_Client *client, UA_UInt32 subId, void *subContext,
                         UA_UInt32 monId, void *monContext, UA_DataValue *value) {
    (void)client; (void)subId; (void)subContext; (void)monId; (void)monContext;
    if(value && value->hasValue)
        notifications++;
}
static void *serverThread(void *arg) {
    UA_Server *s = (UA_Server*)arg;
    assert(UA_Server_run_startup(s) == UA_STATUSCODE_GOOD);
    while(!stopServer)
        UA_Server_run_iterate(s, true);
    UA_Server_run_shutdown(s);
    return NULL;
}

static void *concurrentClient(void *arg) {
    ClientJob *job = (ClientJob*)arg;
    UA_Client *client = UA_Client_new();
    assert(client);
    assert(UA_ClientConfig_setDefault(UA_Client_getConfig(client)) == UA_STATUSCODE_GOOD);
    if(UA_Client_connect(client, "opc.tcp://localhost:4840") != UA_STATUSCODE_GOOD) {
        __sync_fetch_and_add(&connectionRejected, 1);
        UA_Client_delete(client);
        return NULL;
    }
    UA_Variant value;
    UA_Variant_init(&value);
    assert(UA_Client_readValueAttribute(client, job->node, &value) == UA_STATUSCODE_GOOD);
    UA_Variant_clear(&value);
    UA_Client_disconnect(client);
    UA_Client_delete(client);
    return NULL;
}

static void testPrimitives(void) {
#ifdef UA_ENABLE_ADAPTIVE_RUNTIME
    UA_AdaptiveRuntime r;
    UA_AdaptiveRuntime_init(&r);
    for(unsigned i = 1; i <= 100; i++)
        UA_AdaptiveRuntime_recordLatency(&r.service, i);
    assert(r.service.count == 100 && UA_AdaptiveRuntime_percentile(&r.service, 95) > 0);
    for(unsigned i = 0; i < UA_ADAPTIVE_DIAGNOSTIC_CAPACITY + 3; i++)
        UA_AdaptiveRuntime_recordEvent(&r.diagnostics, i, 7, i * 2);
    assert(r.diagnostics.count == UA_ADAPTIVE_DIAGNOSTIC_CAPACITY && r.diagnostics.overwritten == 3);
    r.sessions.budget = 1;
    assert(UA_AdaptiveRuntime_admitSession(&r.sessions));
    assert(!UA_AdaptiveRuntime_admitSession(&r.sessions));
    UA_AdaptiveRuntime_releaseSession(&r.sessions);
    r.fairness.participants = 2;
    assert(UA_AdaptiveRuntime_nextFair(&r.fairness) == 0);
    assert(UA_AdaptiveRuntime_nextFair(&r.fairness) == 1);
    r.fairness = (UA_AdaptiveFairnessScheduler){0};
    r.fairness.participants = 3;
    for(unsigned i = 0; i < 300; i++)
        UA_AdaptiveRuntime_nextFair(&r.fairness);
    assert(r.fairness.dispatches[0] == 100 && r.fairness.dispatches[1] == 100 &&
           r.fairness.dispatches[2] == 100);
    char json[512];
    assert(UA_AdaptiveRuntime_exportJson(&r, json, sizeof(json)) > 0);
    assert(json[0] == '{');
#endif
}

int main(void) {
    testPrimitives();
    UA_ServerConfig sc;
    memset(&sc, 0, sizeof(sc));
    assert(UA_ServerConfig_setDefault(&sc) == UA_STATUSCODE_GOOD);
    UA_Server *server = UA_Server_newWithConfig(&sc);
    assert(server);
    UA_VariableAttributes attr = UA_VariableAttributes_default;
    UA_Int32 value = 42;
    UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_INT32]);
    attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
    attr.userAccessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
    UA_NodeId node = UA_NODEID_STRING(1, "adaptive-value");
    assert(UA_Server_addVariableNode(server, node,
        UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER),
        UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
        UA_QUALIFIEDNAME(1, "adaptive-value"),
        UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE), attr, NULL, NULL) == UA_STATUSCODE_GOOD);
    pthread_t thread;
    assert(pthread_create(&thread, NULL, serverThread, server) == 0);
    sleep(1);
    UA_Client *client = UA_Client_new();
    assert(client);
    assert(UA_ClientConfig_setDefault(UA_Client_getConfig(client)) == UA_STATUSCODE_GOOD);
    assert(UA_Client_connect(client, "opc.tcp://localhost:4840") == UA_STATUSCODE_GOOD);
    UA_CreateSubscriptionRequest subReq = UA_CreateSubscriptionRequest_default();
    subReq.requestedPublishingInterval = 100.0;
    UA_CreateSubscriptionResponse subResp =
        UA_Client_Subscriptions_create(client, subReq, NULL, NULL, NULL);
    assert(subResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD);
    UA_MonitoredItemCreateRequest monReq =
        UA_MonitoredItemCreateRequest_default(node);
    UA_MonitoredItemCreateResult monResp = UA_Client_MonitoredItems_createDataChange(
        client, subResp.subscriptionId, UA_TIMESTAMPSTORETURN_BOTH, monReq,
        NULL, onDataChange, NULL);
    assert(monResp.statusCode == UA_STATUSCODE_GOOD);
    UA_CreateSubscriptionResponse subResp2 =
        UA_Client_Subscriptions_create(client, subReq, NULL, NULL, NULL);
    assert(subResp2.responseHeader.serviceResult == UA_STATUSCODE_GOOD);
    UA_MonitoredItemCreateResult monResp2 = UA_Client_MonitoredItems_createDataChange(
        client, subResp2.subscriptionId, UA_TIMESTAMPSTORETURN_BOTH, monReq,
        NULL, onDataChange, NULL);
    assert(monResp2.statusCode == UA_STATUSCODE_GOOD);
    UA_SetPublishingModeRequest pause;
    UA_SetPublishingModeRequest_init(&pause);
    pause.publishingEnabled = false;
    pause.subscriptionIdsSize = 1;
    pause.subscriptionIds = &subResp.subscriptionId;
    UA_SetPublishingModeResponse pauseResponse =
        UA_Client_Subscriptions_setPublishingMode(client, pause);
    assert(pauseResponse.responseHeader.serviceResult == UA_STATUSCODE_GOOD);
    UA_SetPublishingModeResponse_clear(&pauseResponse);
    UA_Variant readValue;
    UA_Variant_init(&readValue);
    assert(UA_Client_readValueAttribute(client, node, &readValue) == UA_STATUSCODE_GOOD);
    assert(UA_Variant_isScalar(&readValue) && readValue.type == &UA_TYPES[UA_TYPES_INT32]);
    assert(*(UA_Int32*)readValue.data == 42);
    UA_Variant_clear(&readValue);
    UA_Int32 changed = 43;
    UA_Variant writeValue;
    UA_Variant_setScalar(&writeValue, &changed, &UA_TYPES[UA_TYPES_INT32]);
    assert(UA_Client_writeValueAttribute(client, node, &writeValue) == UA_STATUSCODE_GOOD);
    for(UA_Int32 burst = 44; burst < 54; burst++) {
        UA_Variant_setScalar(&writeValue, &burst, &UA_TYPES[UA_TYPES_INT32]);
        assert(UA_Client_writeValueAttribute(client, node, &writeValue) == UA_STATUSCODE_GOOD);
        usleep(300000);
    }
#ifdef UA_ENABLE_ADAPTIVE_RUNTIME
    UA_AdaptiveRuntime *runtime = UA_Server_getAdaptiveRuntime(server);
    assert(runtime && runtime->reliability.dropped > 0);
    pause.publishingEnabled = true;
    pauseResponse = UA_Client_Subscriptions_setPublishingMode(client, pause);
    assert(pauseResponse.responseHeader.serviceResult == UA_STATUSCODE_GOOD);
    UA_SetPublishingModeResponse_clear(&pauseResponse);
    UA_Client_run_iterate(client, 500);
    assert(notifications > 0);
    assert(runtime && runtime->reliability.notifications > 0);
    assert(runtime->diagnostics.count > 0);
    assert(runtime->backpressure.accepted > 0);
    assert(runtime->publish.count > 0);
    assert(runtime->fairness.participants == 2);
    assert(runtime->fairness.dispatched > 0);
#endif
    pthread_t clients[3];
    ClientJob job = {node};
#ifdef UA_ENABLE_ADAPTIVE_RUNTIME
    runtime->sessions.budget = 1;
#endif
    for(unsigned i = 0; i < 3; i++)
        assert(pthread_create(&clients[i], NULL, concurrentClient, &job) == 0);
    for(unsigned i = 0; i < 3; i++)
        pthread_join(clients[i], NULL);
#ifdef UA_ENABLE_ADAPTIVE_RUNTIME
    assert(connectionRejected == 3 && runtime->sessions.rejected >= 3);
#else
    assert(connectionRejected == 0);
#endif
#ifdef UA_ENABLE_ADAPTIVE_RUNTIME
    UA_Client_Subscriptions_deleteSingle(client, subResp.subscriptionId);
    UA_Client_Subscriptions_deleteSingle(client, subResp2.subscriptionId);
    UA_CreateSubscriptionResponse_clear(&subResp);
    UA_CreateSubscriptionResponse_clear(&subResp2);
    UA_Client_disconnect(client);
    UA_Client_delete(client);
    usleep(300000);
    UA_Client *recovered = UA_Client_new();
    assert(recovered);
    assert(UA_ClientConfig_setDefault(UA_Client_getConfig(recovered)) == UA_STATUSCODE_GOOD);
    assert(UA_Client_connect(recovered, "opc.tcp://localhost:4840") == UA_STATUSCODE_GOOD);
    UA_Variant recoveredValue;
    UA_Variant_init(&recoveredValue);
    assert(UA_Client_readValueAttribute(recovered, node, &recoveredValue) == UA_STATUSCODE_GOOD);
    UA_Variant_clear(&recoveredValue);
    UA_Client_disconnect(recovered);
    UA_Client_delete(recovered);
    char runtimeJson[1024];
    assert(UA_AdaptiveRuntime_exportJson(runtime, runtimeJson, sizeof(runtimeJson)) > 0);
    printf("adaptive_runtime_snapshot=%s\n", runtimeJson);
#endif
    UA_RuntimeObservation *observation = UA_Server_getRuntimeObservation(server);
    assert(observation);
    printf("runtime_observation={\"queue_peak\":%u,\"publish_dispatches\":%u,\"max_participants\":%u}\n",
           observation->notification_queue_peak, observation->publish_dispatches,
           observation->max_publish_participants);
    stopServer = 1;
    pthread_join(thread, NULL);
#ifdef UA_ENABLE_ADAPTIVE_RUNTIME
    assert(runtime && runtime->sessions.admitted >= 2 && runtime->sessions.used == 0);
#endif
    assert(UA_Server_delete(server) == UA_STATUSCODE_GOOD);

    /* Reconnect after the server lifecycle has been cleanly restarted. */
    memset(&sc, 0, sizeof(sc));
    assert(UA_ServerConfig_setDefault(&sc) == UA_STATUSCODE_GOOD);
    server = UA_Server_newWithConfig(&sc);
    assert(server);
    attr = UA_VariableAttributes_default;
    value = 42;
    UA_Variant_setScalar(&attr.value, &value, &UA_TYPES[UA_TYPES_INT32]);
    attr.accessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
    attr.userAccessLevel = UA_ACCESSLEVELMASK_READ | UA_ACCESSLEVELMASK_WRITE;
    assert(UA_Server_addVariableNode(server, node,
        UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER),
        UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
        UA_QUALIFIEDNAME(1, "adaptive-value"),
        UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE), attr, NULL, NULL) == UA_STATUSCODE_GOOD);
    stopServer = 0;
    assert(pthread_create(&thread, NULL, serverThread, server) == 0);
    sleep(1);
    client = UA_Client_new();
    assert(client);
    assert(UA_ClientConfig_setDefault(UA_Client_getConfig(client)) == UA_STATUSCODE_GOOD);
    assert(UA_Client_connect(client, "opc.tcp://localhost:4840") == UA_STATUSCODE_GOOD);
    UA_Variant_init(&readValue);
    assert(UA_Client_readValueAttribute(client, node, &readValue) == UA_STATUSCODE_GOOD);
    UA_Variant_clear(&readValue);
    UA_Client_disconnect(client);
    UA_Client_delete(client);
    stopServer = 1;
    pthread_join(thread, NULL);
    assert(UA_Server_delete(server) == UA_STATUSCODE_GOOD);
    puts("adaptive_runtime: PASS");
    return 0;
}
