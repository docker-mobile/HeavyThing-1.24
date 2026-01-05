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
	; advanced_config.inc: Configuration options for advanced features
	;

globals
{
	; Headers and security
	enable_hsts		dq	1	; Strict-Transport-Security
	enable_cors		dq	1	; Cross-Origin Resource Sharing
	cors_allowed_origin	dq	0	; e.g., "https://example.com" or "*"
	enable_cache_headers	dq	1	; Cache-Control, ETag, Last-Modified
	
	; Performance and monitoring
	enable_metrics		dq	1	; Request/response metrics
	enable_logging		dq	1	; Configurable logging
	log_level_config	dq	1	; 0=DEBUG, 1=INFO, 2=WARN, 3=ERROR
	enable_debug_mode	dq	0	; Verbose debugging output
	
	; Compression
	enable_gzip		dq	1	; Gzip compression
	gzip_compression_level	dq	6	; 1-9
	gzip_min_size		dq	1024	; Min bytes to compress
	
	; Connections and pooling
	enable_keep_alive	dq	1	; HTTP Keep-Alive
	max_connections_pool	dq	100	; Max pooled connections
	connection_timeout	dq	30000	; Milliseconds
	
	; Request tracing
	enable_request_tracing	dq	0	; X-Trace-ID headers
	trace_request_bodies	dq	0	; Log request bodies
	trace_response_bodies	dq	0	; Log response bodies
	
	; Reverse proxy
	enable_proxy_mode	dq	0	; Reverse proxy functionality
	proxy_load_balance	dq	0	; 0=round-robin, 1=least-conn
	
	; Lifecycle
	enable_health_check	dq	1	; /health endpoint
	graceful_shutdown_timeout dq	30000	; Milliseconds
}

	; Load configuration (can be called to reload)
falign
advanced_config$load:
	prolog	advanced_config$load
	; Initialize all subsystems based on configuration
	cmp	qword [enable_hsts], 0
	je	.skip_hsts_init
	mov	qword [hsts_enabled], 1
.skip_hsts_init:
	cmp	qword [enable_cors], 0
	je	.skip_cors_init
	mov	qword [cors_enabled], 1
	; if cors_allowed_origin not set, default to "*"
	cmp	qword [cors_allowed_origin], 0
	jne	.cors_already_set
	mov	rdi, .default_origin
	call	string$copy
	mov	[cors_allowed_origin], rax
.cors_already_set:
.skip_cors_init:
	cmp	qword [enable_cache_headers], 0
	je	.skip_cache_init
	mov	qword [cache_enabled], 1
.skip_cache_init:
	cmp	qword [enable_metrics], 0
	je	.skip_metrics_init
	mov	qword [metrics_enabled], 1
	call	metrics$init
.skip_metrics_init:
	cmp	qword [enable_logging], 0
	je	.skip_logging_init
	mov	qword [log_level], [log_level_config]
	mov	qword [debug_mode], [enable_debug_mode]
.skip_logging_init:
	cmp	qword [enable_gzip], 0
	je	.skip_compression_init
	mov	qword [compression_enabled], 1
	mov	qword [compression_level], [gzip_compression_level]
	mov	qword [compression_threshold], [gzip_min_size]
.skip_compression_init:
	cmp	qword [enable_keep_alive], 0
	je	.skip_pooling_init
	call	pooling$init
.skip_pooling_init:
	cmp	qword [enable_request_tracing], 0
	je	.skip_tracing_init
	mov	qword [tracing_enabled], 1
	mov	qword [trace_request_bodies], [trace_request_bodies]
	mov	qword [trace_response_bodies], [trace_response_bodies]
.skip_tracing_init:
	cmp	qword [enable_proxy_mode], 0
	je	.skip_proxy_init
	call	proxy$init
.skip_proxy_init:
	epilog
cleartext .default_origin, '*'
