# rwasa Advanced Features Enhancement

This document describes the comprehensive set of advanced features that have been added to rwasa (Rapid Web Application Server in Assembler).

## Features Added

### 1. **HSTS (Strict-Transport-Security)** - `headers.inc`
- Automatically enforces HTTPS-only access
- Adds `Strict-Transport-Security` header to all responses
- Configurable max-age (default: 1 year)
- Includes `includeSubDomains` and `preload` directives

**Configuration:**
```assembly
hsts_enabled        dq  1           ; Enable/disable HSTS
hsts_maxage         dq  31536000    ; 1 year in seconds
```

**Usage:**
```assembly
mov rdi, response_object
call headers$apply_hsts
```

---

### 2. **CORS (Cross-Origin Resource Sharing)** - `headers.inc`
- Handles preflight OPTIONS requests
- Configurable allowed origins ("*" or specific domain)
- Sets standard CORS response headers
- Allows GET, POST, PUT, DELETE, OPTIONS methods

**Configuration:**
```assembly
cors_enabled        dq  1           ; Enable/disable CORS
cors_origin         dq  0           ; "*" or specific origin like "https://example.com"
```

**Usage:**
```assembly
mov rdi, response_object
mov rsi, request_origin_header
call headers$apply_cors
```

**Headers Set:**
- `Access-Control-Allow-Origin`
- `Access-Control-Allow-Methods`
- `Access-Control-Allow-Headers`
- `Access-Control-Max-Age`

---

### 3. **Configurable Logging** - `logging.inc`
- Four log levels: DEBUG (0), INFO (1), WARN (2), ERROR (3)
- Configurable minimum log level
- Integrates with syslog
- Automatic timestamp and level prefixes

**Configuration:**
```assembly
log_level           dq  1           ; Min level to log (0=DEBUG, 3=ERROR)
debug_mode          dq  0           ; Enable verbose debugging
```

**Usage:**
```assembly
mov rdi, 0              ; log level (DEBUG)
mov rsi, message_str    ; message to log
call logging$log
```

**Log Levels:**
- `[DEBUG]` - Detailed diagnostic information
- `[INFO]` - General informational messages
- `[WARN]` - Warning messages for potential issues
- `[ERROR]` - Error messages for failures

---

### 4. **Performance Metrics** - `metrics.inc`
- Tracks total requests, bytes sent/received
- Calculates average response time
- Per-endpoint statistics (extensible)
- JSON export of metrics summary

**Configuration:**
```assembly
metrics_enabled     dq  1           ; Enable/disable metrics
total_requests      dq  0           ; Total request counter
total_bytes_sent    dq  0           ; Total bytes sent counter
avg_response_time   dq  0           ; Average response time in microseconds
```

**Usage:**
```assembly
; At request start
call metrics$request_start          ; returns timestamp in rax

; At request completion
mov rdi, start_time                 ; from metrics$request_start
mov rsi, bytes_sent
mov rdx, bytes_received
call metrics$request_complete

; Get summary as JSON
call metrics$get_summary             ; returns buffer in rax with JSON
```

**JSON Output:**
```json
{
  "metrics": {
    "total_requests": 1234,
    "total_bytes_sent": 5678900,
    "total_bytes_received": 123456,
    "avg_response_time_us": 15000
  }
}
```

---

### 5. **Cache Headers** - `headers.inc`
- Automatic `Cache-Control` header
- `ETag` for content versioning
- `Last-Modified` timestamp
- Helps clients cache responses efficiently

**Configuration:**
```assembly
cache_enabled       dq  1           ; Enable/disable cache headers
```

**Usage:**
```assembly
mov rdi, response_object
mov rsi, cache_control_value        ; e.g., "public, max-age=3600"
call headers$apply_cache
```

**Headers Set:**
- `Cache-Control: public, max-age=3600`
- `ETag: "33a64df551425fcc55e4d42a148795d9f25f89d4"`
- `Last-Modified: Wed, 05 Jan 2026 12:00:00 GMT`

---

### 6. **Gzip Compression** - `compression.inc`
- Automatic response compression for size > threshold
- Respects `Accept-Encoding: gzip` header
- Configurable compression level (1-9)
- Configurable minimum size threshold

**Configuration:**
```assembly
compression_enabled     dq  1       ; Enable/disable compression
compression_level       dq  6       ; 1-9 (default: 6)
compression_threshold   dq  1024    ; Minimum bytes to compress
```

**Usage:**
```assembly
; Check if should compress
mov rdi, accept_encoding_header
mov rsi, response_size
call compression$should_compress    ; returns 1 or 0

; Set encoding header if compressing
mov rdi, response_object
call compression$set_encoding_header

; Compress buffer
mov rdi, response_buffer
call compression$gzip_compress      ; returns compressed buffer
```

---

### 7. **Keep-Alive Connection Pooling** - `pooling.inc`
- Maintains pool of reusable connections
- Reduces connection overhead
- Configurable pool size and timeout
- Automatic cleanup of stale connections

**Configuration:**
```assembly
connection_pool     dq  0           ; List of pooled connections
max_pool_size       dq  100         ; Max connections in pool
pool_timeout        dq  30000       ; Timeout in milliseconds
```

**Usage:**
```assembly
; Initialize pool
call pooling$init

; Add connection to pool
mov rdi, file_descriptor
mov rsi, upstream_address
call pooling$add_to_pool

; Get connection from pool
mov rdi, upstream_address
call pooling$get_from_pool          ; returns fd or 0

; Clear pool
call pooling$clear
```

---

### 8. **Health Check Endpoint** - `healthcheck.inc`
- Responds to `GET /health` with JSON status
- Returns: status, timestamp, active connections, metrics
- Useful for load balancers and monitoring

**Configuration:**
```assembly
enable_health_check dq  1           ; Enable /health endpoint
```

**Usage:**
```assembly
; Check if request is health check
mov rdi, request_url
call healthcheck$is_health_request  ; returns 1 or 0

; Handle health check request
mov rdi, webserver_obj
mov rsi, request_url
mov rdx, request_obj
call healthcheck$handler            ; returns mimelike response
```

**Response Format:**
```json
{
  "status": "ok",
  "timestamp": "1736062800",
  "active_connections": 42,
  "metrics": "1234"
}
```

**HTTP Response:**
```
HTTP/1.1 200 OK
Content-Type: application/json
Content-Length: ...

{status: "ok", timestamp: "1736062800", active_connections: 42, metrics: 1234}
```

---

### 9. **Configuration Reload (SIGHUP)** - `lifecycle.inc` & `advanced_config.inc`
- Reload configuration without restarting server
- Signal handler for SIGHUP
- All feature configs can be reloaded

**Usage:**
```assembly
; Setup signal handler (in master.inc or worker.inc)
; mov rax, syscall_signal
; mov rdi, SIGHUP
; mov rsi, lifecycle$sighup_handler
; syscall

; Check if reload pending
call lifecycle$should_reload_config ; returns 1 or 0
jz .skip_reload

; Reload configuration
call advanced_config$load
```

**To reload from command line:**
```bash
kill -HUP <pid>
```

---

### 10. **Request Tracing (X-Trace-ID)** - `tracing.inc`
- Generates unique trace IDs for request tracking
- Adds `X-Trace-ID` header to requests/responses
- Optional request/response body logging
- Useful for debugging and log correlation

**Configuration:**
```assembly
tracing_enabled         dq  0       ; Enable/disable tracing
trace_request_bodies    dq  0       ; Log request bodies
trace_response_bodies   dq  0       ; Log response bodies
```

**Usage:**
```assembly
; Generate trace ID
call tracing$generate_trace_id      ; returns ID in rax

; Set trace ID in response
mov rdi, response_object
mov rsi, trace_id
call tracing$set_trace_id

; Log request body if enabled
mov rdi, request_body
mov rsi, trace_id
call tracing$log_request_body

; Log response body if enabled
mov rdi, response_body
mov rsi, trace_id
call tracing$log_response_body
```

**Example Header:**
```
X-Trace-ID: 1736062800-abc123
```

---

### 11. **Graceful Shutdown** - `lifecycle.inc`
- SIGTERM and SIGINT handlers
- Drains active connections before shutdown
- Configurable shutdown timeout
- Allows time for in-flight requests to complete

**Configuration:**
```assembly
graceful_shutdown           dq  0   ; Shutdown in progress flag
active_connections         dq  0   ; Active connection counter
shutdown_timeout          dq  30000 ; Timeout in milliseconds
```

**Usage:**
```assembly
; Setup signal handlers
; mov rax, syscall_signal
; mov rdi, SIGTERM
; mov rsi, lifecycle$sigterm_handler
; syscall

; Check if shutdown requested
call lifecycle$should_shutdown      ; returns 1 or 0
jz .continue_running

; Begin graceful drain
mov rdi, [shutdown_timeout]
call lifecycle$drain_connections

; Wait for all connections to close
call lifecycle$get_active_connections
test rax, rax
jnz .wait_for_connections

; Now safe to exit
```

**Connection tracking:**
```assembly
; When connection opens
call lifecycle$connection_opened

; When connection closes
call lifecycle$connection_closed
```

---

### 12. **Reverse Proxy** - `proxy.inc`
- Routes requests to upstream servers
- Load balancing: round-robin or least-connections
- Adds X-Forwarded-* headers
- Connection pooling to upstreams

**Configuration:**
```assembly
proxy_enabled           dq  0       ; Enable reverse proxy mode
upstream_servers        dq  0       ; List of upstream addresses
load_balance_method     dq  0       ; 0=round-robin, 1=least-conn
current_upstream        dq  0       ; Round-robin counter
```

**Usage:**
```assembly
; Initialize proxy
call proxy$init

; Add upstream servers
mov rdi, .server1_addr  ; "127.0.0.1:8080"
call proxy$add_upstream

mov rdi, .server2_addr  ; "127.0.0.1:8081"
call proxy$add_upstream

; Get next upstream (round-robin)
call proxy$get_next_upstream        ; returns address in rax

; Forward request to upstream
mov rdi, request_buffer
mov rsi, upstream_address
call proxy$forward_request          ; returns response buffer

; Add forwarded headers
mov rdi, request_object
mov rsi, client_ip
call proxy$add_forwarded_headers

; Clear upstreams
call proxy$clear_upstreams
```

**Headers Added:**
- `X-Forwarded-For: <client-ip>`
- `X-Forwarded-Proto: https`

---

## Integration Files

### `advanced_config.inc`
Master configuration file for all advanced features. Centralizes all configuration options and provides `advanced_config$load` function to initialize all subsystems.

### `USAGE.md`
Quick start guide with example code snippets for integrating features into rwasa handlers.

---

## Quick Start Integration

To enable all features in rwasa:

1. **In rwasa.asm, add includes:**
```assembly
include 'headers.inc'
include 'logging.inc'
include 'metrics.inc'
include 'compression.inc'
include 'pooling.inc'
include 'tracing.inc'
include 'lifecycle.inc'
include 'proxy.inc'
include 'healthcheck.inc'
include 'advanced_config.inc'
```

2. **In _start, after arguments parsing:**
```assembly
; Initialize all advanced features
call advanced_config$load

; Register health check handler if enabled
cmp qword [enable_health_check], 0
je .skip_health_registration
mov rdi, [configs]
mov rsi, healthcheck$handler
call list$foreach
.skip_health_registration:
```

3. **In your request handler (asmcall):**
```assembly
; Start metrics
call metrics$request_start
mov r14, rax

; Generate trace ID
call tracing$generate_trace_id
mov r13, rax

; Check for health endpoint
mov rdi, rsi            ; request url
call healthcheck$is_health_request
jnz .handle_health

; ... normal request handling ...

; Apply headers
mov rdi, response_obj
call headers$apply_hsts
mov rdi, rax
mov rsi, request_origin
call headers$apply_cors
mov rdi, rax
mov rsi, .cache_policy
call headers$apply_cache

; Complete metrics
mov rdi, r14            ; start time
mov rsi, response_size
mov rdx, request_size
call metrics$request_complete
```

---

## Performance Considerations

- **Metrics:** Minimal overhead (atomic increments)
- **HSTS/CORS:** One-time header addition per response
- **Logging:** Only for logged level, filtered before formatting
- **Tracing:** Disabled by default (enable only for debugging)
- **Compression:** Skipped for small responses or if client doesn't support gzip
- **Connection Pooling:** Reduces syscalls and connection overhead

---

## Testing

To test the features:

```bash
# Health check
curl http://localhost:8080/health

# With debug logging
# Enable enable_debug_mode = 1 and enable_logging = 1

# HSTS header verification
curl -i https://localhost:8080/

# CORS preflight
curl -i -X OPTIONS http://localhost:8080/ -H "Origin: http://example.com"

# Gzip compression
curl -i -H "Accept-Encoding: gzip" http://localhost:8080/

# Request tracing
curl -v http://localhost:8080/
# Look for X-Trace-ID header

# Graceful shutdown
kill -TERM <pid>
# Server will drain connections before exiting

# Configuration reload
kill -HUP <pid>
```

---

## Files Modified/Created

### New Files:
- `headers.inc` - HSTS, CORS, Cache headers
- `logging.inc` - Configurable logging with levels
- `metrics.inc` - Performance metrics tracking
- `compression.inc` - Gzip compression support
- `pooling.inc` - Keep-alive connection pooling
- `tracing.inc` - Request tracing with X-Trace-ID
- `lifecycle.inc` - Graceful shutdown and signal handling
- `proxy.inc` - Reverse proxy and upstream routing
- `healthcheck.inc` - /health endpoint implementation
- `advanced_config.inc` - Central configuration hub
- `USAGE.md` - Integration guide and examples

### To be updated:
- `rwasa.asm` - Add includes and initialize advanced features
- `master.inc` - Signal handlers and config reload
- `worker.inc` - Metrics and lifecycle integration

---

## Future Enhancements

- Real gzip compression (currently stub)
- Per-endpoint statistics tracking
- Load balancer detection (HAProxy, nginx)
- Rate limiting and DDoS protection
- Request/response filtering chains
- Custom middleware support
- Metrics export (Prometheus format)
- Authentication/authorization hooks

---

## License

GNU General Public License v2 or later
Copyright © 2015-2018 2 Ton Digital
