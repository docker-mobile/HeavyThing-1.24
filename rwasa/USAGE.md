	; ------------------------------------------------------------------------
	; HeavyThing x86_64 assembly language library and showcase programs
	; Copyright © 2015-2018 2 Ton Digital 
	; Homepage: https://2ton.com.au/
	; Author: Jeff Marrison <jeff@2ton.com.au>
	;       
	; This file is part of the HeavyThing library.
	;       
	; HeavyThing is free software: you can redistribute it and/or modify
	; it under the terms of the GNU General Public License, or
	; (at your option) any later version.
	;       
	; HeavyThing is distributed in the hope that it will be useful, 
	; but WITHOUT ANY WARRANTY; without even the implied warranty of
	; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the 
	; GNU General Public License for more details.
	;       
	; You should have received a copy of the GNU General Public License along
	; with the HeavyThing library. If not, see <http://www.gnu.org/licenses/>.
	; ------------------------------------------------------------------------
	;       
	; USAGE.md: Guide for using the new advanced features in rwasa
	;
	; This document describes how to integrate and use the new advanced
	; features added to rwasa.
	;
	; === FEATURES ADDED ===
	;
	; 1. HSTS (Strict-Transport-Security)
	;    - Automatically adds HSTS header to all HTTPS responses
	;    - Configure with: enable_hsts = 1, hsts_maxage = 31536000
	;    - Enforces HTTPS-only access
	;
	; 2. CORS (Cross-Origin Resource Sharing)
	;    - Handles preflight OPTIONS requests
	;    - Configurable allowed origins ("*" for all, or specific domain)
	;    - Configure with: enable_cors = 1, cors_allowed_origin = "*"
	;    - Sets Access-Control headers automatically
	;
	; 3. Request/Response Logging with Levels
	;    - Levels: 0=DEBUG, 1=INFO, 2=WARN, 3=ERROR
	;    - Usage: logging$log(level, message)
	;    - Example: mov rdi, 1; mov rsi, .info_message; call logging$log
	;    - Configure with: enable_logging = 1, log_level_config = 1
	;
	; 4. Performance Metrics
	;    - Tracks: total requests, bytes sent/received, avg response time
	;    - Usage: metrics$request_start, metrics$request_complete
	;    - Get summary: metrics$get_summary returns JSON buffer
	;    - Configure with: enable_metrics = 1
	;
	; 5. Cache Headers (ETag, Last-Modified, Cache-Control)
	;    - Automatically added to responses
	;    - Simple implementation for demo purposes
	;    - Can be enhanced with actual hash-based ETags
	;    - Configure with: enable_cache_headers = 1
	;
	; 6. Gzip Compression
	;    - Automatically compresses responses when size > threshold
	;    - Checks Accept-Encoding: gzip header
	;    - Configure with: enable_gzip = 1, gzip_min_size = 1024
	;    - Currently a stub (needs real gzip integration)
	;
	; 7. Keep-Alive Connection Pooling
	;    - Maintains pool of connections to upstream servers
	;    - Usage: pooling$add_to_pool(fd, address)
	;    - Get from pool: pooling$get_from_pool(address)
	;    - Configure with: enable_keep_alive = 1, max_connections_pool = 100
	;
	; 8. Health Check Endpoint
	;    - Responds to GET /health with JSON status
	;    - Returns: status, timestamp, active connections, metrics
	;    - Register with: webservercfg$function_map(healthcheck_handler)
	;    - Configure with: enable_health_check = 1
	;
	; 9. Configuration Reload (SIGHUP)
	;    - Send SIGHUP to process to trigger config reload
	;    - Handler: lifecycle$sighup_handler
	;    - Check with: lifecycle$should_reload_config
	;    - Reload with: advanced_config$load
	;
	; 10. Request Tracing (X-Trace-ID)
	;     - Adds X-Trace-ID header to all requests
	;     - Usage: tracing$generate_trace_id, tracing$set_trace_id
	;     - Log bodies: tracing$log_request_body, tracing$log_response_body
	;     - Configure with: enable_request_tracing = 1
	;
	; 11. Graceful Shutdown (SIGTERM/SIGINT)
	;     - Handlers: lifecycle$sigterm_handler, lifecycle$sigint_handler
	;     - Check with: lifecycle$should_shutdown
	;     - Drain connections: lifecycle$drain_connections(timeout_ms)
	;     - Wait for active connections to close
	;
	; 12. Reverse Proxy
	;     - Routes requests to upstream servers
	;     - Load balancing: round-robin or least-connections
	;     - Usage: proxy$add_upstream(address), proxy$get_next_upstream
	;     - Forward: proxy$forward_request(request, upstream)
	;     - Configure with: enable_proxy_mode = 1, proxy_load_balance = 0
	;
	; === QUICK START ===
	;
	; In rwasa.asm _start function:
	;
	;   1. Call advanced_config$load to initialize all features
	;   2. Register healthcheck$handler if enable_health_check = 1
	;   3. Setup signal handlers:
	;      - SIGTERM -> lifecycle$sigterm_handler
	;      - SIGINT -> lifecycle$sigint_handler
	;      - SIGHUP -> lifecycle$sighup_handler
	;   4. In request handler:
	;      - Call metrics$request_start at beginning
	;      - Check healthcheck$is_health_request for /health
	;      - Call headers$apply_hsts/cors/cache for all responses
	;      - Call metrics$request_complete at end
	;
	; === EXAMPLE INTEGRATION ===
	;
	; Enhanced asmcall handler:
	;
	;   falign
	;   asmcall:
	;       prolog asmcall
	;       push rbx r12 r13 r14
	;       
	;       ; start metrics
	;       call metrics$request_start
	;       mov r14, rax        ; save start time
	;       
	;       ; generate trace ID
	;       call tracing$generate_trace_id
	;       mov r13, rax        ; save trace ID
	;       
	;       ; check for health endpoint
	;       mov rdi, rsi        ; request url
	;       call healthcheck$is_health_request
	;       test eax, eax
	;       jz .not_health
	;       call healthcheck$handler
	;       mov rbx, rax
	;       jmp .send_response
	;       
	;   .not_health:
	;       ; normal request handling
	;       call buffer$new
	;       mov r12, rax
	;       
	;       ; ... build response ...
	;       
	;       ; create mimelike response
	;       call mimelike$new
	;       mov rbx, rax
	;       
	;   .send_response:
	;       ; apply security headers
	;       mov rdi, rbx
	;       call headers$apply_hsts
	;       
	;       ; apply CORS if enabled
	;       mov rdi, rax
	;       mov rsi, [request_origin]
	;       call headers$apply_cors
	;       
	;       ; apply cache headers
	;       mov rdi, rax
	;       mov rsi, .cache_control_max_age
	;       call headers$apply_cache
	;       
	;       ; apply trace ID
	;       mov rdi, rax
	;       mov rsi, r13
	;       call tracing$set_trace_id
	;       
	;       ; record metrics
	;       mov rdi, r14        ; start time
	;       mov rsi, [response_size]
	;       mov rdx, [request_size]
	;       call metrics$request_complete
	;       
	;       ; return response
	;       pop r14 r13 r12 rbx
	;       epilog
	;
	; cleartext .cache_control_max_age, 'public, max-age=3600'
