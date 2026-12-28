#ifndef TS3DS_H
#define TS3DS_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TS3DS_VERSION_MAJOR 0
#define TS3DS_VERSION_MINOR 1
#define TS3DS_VERSION_PATCH 0

#define TS3DS_HOSTNAME_MAX 63
#define TS3DS_PATH_MAX 256
#define TS3DS_ERROR_MAX 256

typedef struct ts3ds ts3ds;
typedef struct ts3ds_conn ts3ds_conn;

typedef enum ts3ds_result {
    TS3DS_OK = 0,
    TS3DS_ERR_ARGUMENT = -1,
    TS3DS_ERR_MEMORY = -2,
    TS3DS_ERR_IO = -3,
    TS3DS_ERR_STATE = -4,
    TS3DS_ERR_AUTH_REQUIRED = -5,
    TS3DS_ERR_NETWORK = -6,
    TS3DS_ERR_TIMEOUT = -7,
    TS3DS_ERR_AGAIN = -8,
    TS3DS_ERR_CLOSED = -9,
    TS3DS_ERR_UNSUPPORTED = -10,
    TS3DS_ERR_INTERNAL = -11
} ts3ds_result;

typedef enum ts3ds_status {
    TS3DS_STATUS_IDLE = 0,
    TS3DS_STATUS_STARTING,
    TS3DS_STATUS_REGISTERING,
    TS3DS_STATUS_ONLINE,
    TS3DS_STATUS_STOPPING,
    TS3DS_STATUS_ERROR
} ts3ds_status;

/* Controls which transport may carry WireGuard data. DERP may still be used
 * for path-discovery and Peer Relay allocation control messages in the
 * DIRECT and PEER_RELAY modes. */
typedef enum ts3ds_path_policy {
    TS3DS_PATH_AUTO = 0,
    TS3DS_PATH_DIRECT,
    TS3DS_PATH_PEER_RELAY,
    TS3DS_PATH_DERP
} ts3ds_path_policy;

enum {
    TS3DS_LOG_ERROR = 0,
    TS3DS_LOG_WARNING = 1,
    TS3DS_LOG_INFO = 2,
    TS3DS_LOG_DEBUG = 3,
    TS3DS_LOG_VERBOSE = 4
};

/* The callback may run on a worker thread. Keep it nonblocking and marshal
 * messages to the application's UI thread when necessary. */
typedef void (*ts3ds_log_fn)(void *userdata, int level, const char *message);

typedef struct ts3ds_config {
    /* Used for initial registration or re-registration only. Never persisted
     * by libts3ds. May be NULL when a valid state file already exists. */
    const char *auth_key;

    const char *hostname;    /* default: "dssh-3ds" */
    const char *state_path;  /* default: sdmc:/3ds/3dssh/tailscale.state */
    const char *control_url; /* default: Tailscale SaaS control plane */

    unsigned max_peers;          /* default 8, maximum 64 */
    unsigned connect_timeout_ms; /* default 30000 */
    int enable_derp;
    int enable_direct_udp;
    ts3ds_path_policy path_policy;

    ts3ds_log_fn log; /* NULL disables diagnostic logging */
    void *log_userdata;
    /* Optional synchronous callback: HTTPS URL, NULL for polling,
       empty string on approval. Return zero to cancel. */
    int (*progress)(int stage);
    int (*browser_login)(const char *url);
} ts3ds_config;

void ts3ds_config_init(ts3ds_config *config);
int ts3ds_path_policy_parse(const char *value, ts3ds_path_policy *policy);
const char *ts3ds_path_policy_name(ts3ds_path_policy policy);

ts3ds *ts3ds_new(const ts3ds_config *config);
int ts3ds_up(ts3ds *ts);
/* Call regularly while online to advance the private network stack. */
int ts3ds_poll(ts3ds *ts);
void ts3ds_close(ts3ds *ts);

ts3ds_status ts3ds_get_status(const ts3ds *ts);
/* Host-order dotted-quad layout: 100.64.0.1 is 0x64400001. */
uint32_t ts3ds_get_ipv4(const ts3ds *ts);
/* Read immediately after failure; a later operation may replace it. */
const char *ts3ds_last_error(const ts3ds *ts);

int ts3ds_dial_tcp(ts3ds *ts, const char *host, uint16_t port,
                   ts3ds_conn **out);
/* Return a positive byte count, TS3DS_ERR_AGAIN when the operation would
 * block, or another negative ts3ds_result on failure. */
ssize_t ts3ds_conn_read(ts3ds_conn *conn, void *buffer, size_t length);
ssize_t ts3ds_conn_write(ts3ds_conn *conn, const void *buffer, size_t length);
int ts3ds_conn_is_open(const ts3ds_conn *conn);
void ts3ds_conn_close(ts3ds_conn *conn);

#ifdef __cplusplus
}
#endif

#endif
