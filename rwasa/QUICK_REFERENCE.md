# rwasa Advanced Features - Quick Reference

## All Features at a Glance

### 1. HSTS (Security)
**File:** headers.inc  
**Enable:** `hsts_enabled = 1`  
**Call:** `call headers$apply_hsts`  
**Effect:** Enforces HTTPS-only access  

### 2. CORS (Cross-Origin)
**File:** headers.inc  
**Enable:** `cors_enabled = 1`  
**Call:** `call headers$apply_cors` (pass request_origin)  
**Effect:** Allows cross-origin requests with proper headers  

### 3. Cache Headers
**File:** headers.inc  
**Enable:** `cache_enabled = 1`  
**Call:** `call headers$apply_cache` (pass cache_control_value)  
**Effect:** Sets ETag, Last-Modified, Cache-Control headers  

### 4. Logging (4 levels)
**File:** logging.inc  
**Levels:** 0=DEBUG, 1=INFO, 2=WARN, 3=ERROR  
**Call:** `call logging$log` (pass rdi=level, rsi=message)  
**Config:** `log_level`, `debug_mode`  

### 5. Metrics
**File:** metrics.inc  
**Enable:** `metrics_enabled = 1`  
**Calls:**
- `call metrics$request_start` (at request begin)
- `call metrics$request_complete` (at request end)
- `call metrics$get_summary` (get JSON)  
**Tracks:** total requests, bytes sent/recv, avg response time  

### 6. Gzip Compression
**File:** compression.inc  
**Enable:** `compression_enabled = 1`  
**Calls:**
- `call compression$should_compress`
- `call compression$gzip_compress`
- `call compression$set_encoding_header`  
**Config:** `compression_level`, `compression_threshold`  

### 7. Keep-Alive Pooling
**File:** pooling.inc  
**Calls:**
- `call pooling$init`
- `call pooling$add_to_pool`
- `call pooling$get_from_pool`
- `call pooling$clear`  
**Effect:** Reuses connections, reduces overhead  

### 8. Request Tracing
**File:** tracing.inc  
**Enable:** `tracing_enabled = 1`  
**Calls:**
- `call tracing$generate_trace_id`
- `call tracing$set_trace_id`
- `call tracing$log_request_body`
- `call tracing$log_response_body`  
**Effect:** Adds X-Trace-ID header for debugging  

### 9. Health Check
**File:** healthcheck.inc  
**Enable:** `enable_health_check = 1`  
**Endpoint:** GET /health  
**Response:** JSON with status, timestamp, connections, metrics  
**Calls:**
- `call healthcheck$is_health_request`
- `call healthcheck$handler`  

### 10. Graceful Shutdown
**File:** lifecycle.inc  
**Signals:**
- SIGTERM: `lifecycle$sigterm_handler`
- SIGINT: `lifecycle$sigint_handler`
- SIGHUP: `lifecycle$sighup_handler`  
**Calls:**
- `call lifecycle$should_shutdown`
- `call lifecycle$should_reload_config`
- `call lifecycle$drain_connections`
- `call lifecycle$connection_opened`
- `call lifecycle$connection_closed`  

### 11. Reverse Proxy
**File:** proxy.inc  
**Enable:** `proxy_enabled = 1`  
**Calls:**
- `call proxy$init`
- `call proxy$add_upstream`
- `call proxy$get_next_upstream`
- `call proxy$forward_request`
- `call proxy$add_forwarded_headers`  
**Methods:** Round-robin or least-connections load balancing  

### 12. Config Management
**File:** advanced_config.inc  
**Call:** `call advanced_config$load` (initialize all subsystems)  
**Signal:** Send SIGHUP to reload without restart  

---

## Configuration Master List

```assembly
; Headers & Security
hsts_enabled            dq  1
cors_enabled            dq  1
cors_origin             dq  "*"
cache_enabled           dq  1

; Logging & Metrics
log_level               dq  1       ; 0-3
debug_mode              dq  0
metrics_enabled         dq  1

; Compression
compression_enabled     dq  1
compression_level       dq  6       ; 1-9
compression_threshold   dq  1024

; Pooling
max_pool_size           dq  100
pool_timeout            dq  30000

; Tracing
tracing_enabled         dq  0
trace_request_bodies    dq  0
trace_response_bodies   dq  0

; Proxy
proxy_enabled           dq  0
load_balance_method     dq  0       ; 0=round-robin

; Lifecycle
enable_health_check     dq  1
graceful_shutdown_timeout dq  30000
```

---

## Code Integration Template

```assembly
; In rwasa.asm, add includes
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

; In _start, after arguments
call advanced_config$load

; In request handler (asmcall)
falign
asmcall:
    prolog asmcall
    push rbx r12 r13 r14
    
    ; Track request timing
    call metrics$request_start
    mov r14, rax                    ; save start time
    
    ; Generate trace ID
    call tracing$generate_trace_id
    mov r13, rax                    ; save trace ID
    
    ; Check for health endpoint
    mov rdi, rsi                    ; request url
    call healthcheck$is_health_request
    test eax, eax
    jz .not_health_check
    call healthcheck$handler
    mov rbx, rax
    jmp .apply_headers
    
.not_health_check:
    ; Normal request handling
    call buffer$new
    mov r12, rax
    
    ; ... build response ...
    
    call mimelike$new
    mov rbx, rax
    
.apply_headers:
    ; Apply all response headers
    mov rdi, rbx
    call headers$apply_hsts
    
    mov rdi, rax
    mov rsi, [request_origin]       ; from request headers
    call headers$apply_cors
    
    mov rdi, rax
    mov rsi, .cache_policy
    call headers$apply_cache
    
    ; Add trace ID
    mov rdi, rax
    mov rsi, r13
    call tracing$set_trace_id
    
    ; Record metrics
    mov rdi, r14                    ; start time
    mov rsi, [response_size]
    mov rdx, [request_size]
    call metrics$request_complete
    
    ; Return response
    mov rax, rbx
    pop r14 r13 r12 rbx
    epilog

cleartext .cache_policy, 'public, max-age=3600'
```

---

## Testing Commands

```bash
# Health check
curl -i http://localhost:8080/health

# HSTS header
curl -i https://localhost:8080/

# CORS preflight
curl -i -X OPTIONS http://localhost:8080/ \
  -H "Origin: http://example.com"

# Gzip compression
curl -i -H "Accept-Encoding: gzip" http://localhost:8080/

# Trace ID
curl -v http://localhost:8080/ | grep X-Trace-ID

# Graceful shutdown
kill -TERM <pid>

# Config reload
kill -HUP <pid>

# Metrics (if exposed)
curl http://localhost:8080/metrics
```

---

## Function Reference by Category

### Request/Response
- `headers$apply_hsts` - Add HSTS header
- `headers$apply_cors` - Add CORS headers
- `headers$apply_cache` - Add cache headers
- `tracing$set_trace_id` - Add X-Trace-ID
- `compression$set_encoding_header` - Add Content-Encoding

### Metrics
- `metrics$request_start` → returns timestamp
- `metrics$request_complete` - Record completion
- `metrics$get_summary` → returns JSON buffer
- `lifecycle$get_active_connections` → returns count

### Logging
- `logging$log(level, message)` - Log with level
- `logging$request(url)` - Log request
- `logging$response(status, size)` - Log response

### Lifecycle
- `lifecycle$sigterm_handler` - SIGTERM
- `lifecycle$sigint_handler` - SIGINT
- `lifecycle$sighup_handler` - SIGHUP
- `lifecycle$should_shutdown` → returns bool
- `lifecycle$should_reload_config` → returns bool
- `lifecycle$drain_connections(timeout)`
- `lifecycle$connection_opened`
- `lifecycle$connection_closed`

### Health & Monitoring
- `healthcheck$is_health_request(url)` → returns bool
- `healthcheck$handler` → returns mimelike response

### Proxy
- `proxy$init` - Initialize proxy
- `proxy$add_upstream(address)` - Add upstream
- `proxy$get_next_upstream` → returns address
- `proxy$forward_request` → returns response
- `proxy$add_forwarded_headers`

### Configuration
- `advanced_config$load` - Initialize all features
- `compression$should_compress` → returns bool
- `pooling$init`, `pooling$add_to_pool`, `pooling$get_from_pool`

---

## Configuration Reload Pattern

```assembly
; In main loop
call lifecycle$should_reload_config
test eax, eax
jz .skip_reload

; Reload configuration
call advanced_config$load
mov rdi, 1              ; INFO level
mov rsi, .reload_msg
call logging$log

.skip_reload:
    ; continue normal operation
cleartext .reload_msg, 'Configuration reloaded'
```

---

## Graceful Shutdown Pattern

```assembly
; In main loop
call lifecycle$should_shutdown
test eax, eax
jz .continue_serving

; Begin graceful shutdown
mov rdi, 1              ; INFO level
mov rsi, .shutdown_msg
call logging$log

mov rdi, [graceful_shutdown_timeout]
call lifecycle$drain_connections

; Wait for connections to close
.wait_connections:
call lifecycle$get_active_connections
test rax, rax
jnz .wait_connections

; Now safe to exit
mov eax, syscall_exit
xor edi, edi
syscall

.continue_serving:
    ; serve more requests
cleartext .shutdown_msg, 'Graceful shutdown initiated'
```

---

**Last Updated:** January 5, 2026  
**Version:** 1.24 Enhanced
