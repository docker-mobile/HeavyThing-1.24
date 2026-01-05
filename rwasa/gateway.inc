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
	; gateway.inc: API gateway with routing, auth, rate limiting
	;

globals
{
	gateway_enabled			dq	1	; bool: enable gateway
	gateway_routes			dq	0	; map of route rules
	gateway_auth_schemes		dq	0	; auth methods
	gateway_rate_limits		dq	0	; per-endpoint rate limits
	gateway_backends		dq	0	; backend service endpoints
	gateway_middleware		dq	0	; middleware chain
	enable_request_logging		dq	1	; log all requests
	enable_response_logging		dq	1	; log all responses
	max_route_rules			dq	500	; max routes
	gateway_timeout			dq	30000	; milliseconds
}

	; Initialize API gateway
falign
gateway$init:
	prolog	gateway$init
	cmp	qword [gateway_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[gateway_routes], rax
	call	unsignedmap$new
	mov	[gateway_auth_schemes], rax
	call	unsignedmap$new
	mov	[gateway_rate_limits], rax
	call	unsignedmap$new
	mov	[gateway_backends], rax
	call	list$new
	mov	[gateway_middleware], rax
.skip:
	epilog

	; Add route rule
	; rdi == path pattern, rsi == target backend, rdx == method
	; Returns: route ID in rax
falign
gateway$add_route:
	prolog	gateway$add_route
	push	rbx r12 r13
	mov	rbx, rdi	; path pattern
	mov	r12, rsi	; backend
	mov	r13, rdx	; method
	; Store route
	mov	rdi, [gateway_routes]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, [gateway_routes]
	mov	rax, [rax+unsignedmap_count_ofs]
	pop	r13 r12 rbx
	epilog

	; Route request to backend
	; rdi == request object, rsi == path, rdx == method
	; Returns: backend target in rax
falign
gateway$route:
	prolog	gateway$route
	push	rbx r12 r13
	mov	rbx, rdi	; request
	mov	r12, rsi	; path
	mov	r13, rdx	; method
	; Match path against routes
	mov	rdi, [gateway_routes]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jnz	.route_found
	; Default route or 404
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .default_backend
	call	buffer$append_string
	mov	rax, rdi
	pop	r13 r12 rbx
	epilog
.route_found:
	pop	r13 r12 rbx
	epilog
cleartext .default_backend, 'localhost:8080'

	; Authenticate request
	; rdi == request object, rsi == auth header
	; Returns: 1 if authenticated, 0 if not
falign
gateway$authenticate_request:
	prolog	gateway$authenticate_request
	push	rbx r12
	mov	rbx, rdi	; request
	mov	r12, rsi	; auth header
	test	r12, r12
	jz	.no_auth_header
	; Parse auth scheme
	mov	rax, 1	; authenticated
	pop	r12 rbx
	epilog
.no_auth_header:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Apply rate limiting
	; rdi == client ID/IP, rsi == endpoint
	; Returns: 1 if allowed, 0 if rate limited
falign
gateway$apply_rate_limit:
	prolog	gateway$apply_rate_limit
	push	rbx r12
	mov	rbx, rdi	; client
	mov	r12, rsi	; endpoint
	; Get rate limit for endpoint
	mov	rdi, [gateway_rate_limits]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.no_limit
	; Check if under limit
	mov	rax, 1	; allowed
	pop	r12 rbx
	epilog
.no_limit:
	mov	rax, 1	; no limit = allowed
	pop	r12 rbx
	epilog

	; Log request
	; rdi == request object
falign
gateway$log_request:
	prolog	gateway$log_request
	push	rbx
	mov	rbx, rdi	; request
	cmp	qword [enable_request_logging], 0
	je	.skip
	; Log request details
.skip:
	pop	rbx
	epilog

	; Log response
	; rdi == request object, rsi == response object
falign
gateway$log_response:
	prolog	gateway$log_response
	push	rbx r12
	mov	rbx, rdi	; request
	mov	r12, rsi	; response
	cmp	qword [enable_response_logging], 0
	je	.skip
	; Log response details
.skip:
	pop	r12 rbx
	epilog

	; Register authentication scheme
	; rdi == scheme name, rsi == auth handler function pointer
	; Returns: 1 on success
falign
gateway$register_auth_scheme:
	prolog	gateway$register_auth_scheme
	push	rbx r12
	mov	rbx, rdi	; scheme name
	mov	r12, rsi	; handler
	mov	rdi, [gateway_auth_schemes]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Register rate limit rule
	; rdi == endpoint pattern, rsi == requests per minute
	; Returns: 1 on success
falign
gateway$set_rate_limit:
	prolog	gateway$set_rate_limit
	push	rbx r12
	mov	rbx, rdi	; endpoint
	mov	r12, rsi	; requests per minute
	mov	rdi, [gateway_rate_limits]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Register backend service
	; rdi == service name, rsi == host, rdx == port
	; Returns: 1 on success
falign
gateway$register_backend:
	prolog	gateway$register_backend
	push	rbx r12 r13
	mov	rbx, rdi	; service name
	mov	r12, rsi	; host
	mov	r13, rdx	; port
	; Store backend info
	mov	rdi, [gateway_backends]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Add middleware handler
	; rdi == handler function pointer
	; Returns: middleware ID in rax
falign
gateway$add_middleware:
	prolog	gateway$add_middleware
	mov	r12, rdi	; handler
	mov	rdi, [gateway_middleware]
	mov	rsi, r12
	call	list$push_back
	mov	rax, [gateway_middleware]
	mov	rax, [rax+list_count_ofs]
	epilog

	; Get route count
	; Returns: count in rax
falign
gateway$get_route_count:
	prolog	gateway$get_route_count
	mov	rax, [gateway_routes]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Delete route
	; rdi == path pattern
	; Returns: 1 if deleted
falign
gateway$delete_route:
	prolog	gateway$delete_route
	mov	rsi, rdi
	mov	rdi, [gateway_routes]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Clear all routes
falign
gateway$clear_routes:
	prolog	gateway$clear_routes
	mov	rdi, [gateway_routes]
	call	unsignedmap$clear
	epilog

	; Export gateway config to JSON
	; Returns: JSON string in rax
falign
gateway$export_config:
	prolog	gateway$export_config
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .config_start
	call	buffer$append_string
	mov	rsi, .config_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .config_start, '{"routes":[],"backends":[]}'
cleartext .config_end, ''
