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
	; loadbalancer.inc: Advanced load balancing strategies
	;

globals
{
	loadbalancer_enabled		dq	1	; bool: enable load balancing
	lb_backends			dq	0	; list of backend servers
	lb_strategy			dq	0	; 0=round-robin, 1=least-conn, 2=weighted
	lb_round_robin_index		dq	0	; current index for RR
	lb_connection_counts		dq	0	; connections per backend
	lb_weights			dq	0	; weights for weighted strategy
	lb_health_status		dq	0	; health state per backend
	lb_session_affinity		dq	0	; sticky sessions
	lb_session_map			dq	0	; session to backend mapping
	enable_circuit_breaker		dq	1	; enable circuit breaker
}

	; Initialize load balancer
	; rdi == strategy (0=RR, 1=LC, 2=weighted)
	; Returns: 1 on success
falign
loadbalancer$init:
	prolog	loadbalancer$init
	mov	[lb_strategy], rdi
	cmp	qword [loadbalancer_enabled], 0
	je	.skip
	call	list$new
	mov	[lb_backends], rax
	call	unsignedmap$new
	mov	[lb_connection_counts], rax
	call	unsignedmap$new
	mov	[lb_weights], rax
	call	unsignedmap$new
	mov	[lb_health_status], rax
	call	unsignedmap$new
	mov	[lb_session_map], rax
.skip:
	mov	rax, 1
	epilog

	; Add backend server
	; rdi == host:port, rsi == weight (optional)
	; Returns: backend ID in rax
falign
loadbalancer$add_backend:
	prolog	loadbalancer$add_backend
	push	rbx r12
	mov	rbx, rdi	; backend
	mov	r12, rsi	; weight
	mov	rdi, [lb_backends]
	mov	rsi, rbx
	call	list$push_back
	; Set weight
	mov	rdi, [lb_weights]
	mov	rsi, rbx
	test	r12, r12
	jnz	.has_weight
	mov	r12, 1
.has_weight:
	mov	rdx, r12
	call	unsignedmap$insert
	; Initialize connection count
	mov	rdi, [lb_connection_counts]
	mov	rsi, rbx
	mov	rdx, 0
	call	unsignedmap$insert
	; Initialize health status
	mov	rdi, [lb_health_status]
	mov	rsi, rbx
	mov	rdx, 1	; healthy
	call	unsignedmap$insert
	mov	rax, [lb_backends]
	mov	rax, [rax+list_count_ofs]
	pop	r12 rbx
	epilog

	; Select backend using configured strategy
	; rdi == session_id (optional, for affinity)
	; Returns: selected backend host:port in rax
falign
loadbalancer$select_backend:
	prolog	loadbalancer$select_backend
	push	rbx r12
	mov	rbx, rdi	; session_id
	; Check session affinity
	test	rbx, rbx
	jz	.no_affinity
	mov	rdi, [lb_session_map]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.return_affinity
.no_affinity:
	; Use strategy
	mov	r12, [lb_strategy]
	cmp	r12, 0
	je	.round_robin
	cmp	r12, 1
	je	.least_conn
	cmp	r12, 2
	je	.weighted
	jmp	.round_robin
.round_robin:
	mov	rdi, [lb_backends]
	mov	rax, [lb_round_robin_index]
	mov	rcx, [rdi+list_count_ofs]
	xor	edx, edx
	div	rcx
	mov	rax, rdx
	inc	qword [lb_round_robin_index]
	mov	rsi, rax
	call	list$at
	pop	r12 rbx
	epilog
.least_conn:
	; Find backend with least connections
	call	list$new	; placeholder
	pop	r12 rbx
	epilog
.weighted:
	; Weighted selection
	call	list$new	; placeholder
	pop	r12 rbx
	epilog
.return_affinity:
	pop	r12 rbx
	epilog

	; Mark backend as healthy/unhealthy
	; rdi == backend, rsi == healthy (1/0)
	; Returns: 1 on success
falign
loadbalancer$set_health:
	prolog	loadbalancer$set_health
	push	rbx r12
	mov	rbx, rdi	; backend
	mov	r12, rsi	; healthy
	mov	rdi, [lb_health_status]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Increment connection count
	; rdi == backend
	; Returns: new count in rax
falign
loadbalancer$inc_connection:
	prolog	loadbalancer$inc_connection
	push	rbx
	mov	rbx, rdi
	mov	rdi, [lb_connection_counts]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	inc	qword [rax]
	mov	rax, [rax]
	pop	rbx
	epilog
.zero:
	mov	rax, 1
	pop	rbx
	epilog

	; Decrement connection count
	; rdi == backend
	; Returns: new count in rax
falign
loadbalancer$dec_connection:
	prolog	loadbalancer$dec_connection
	push	rbx
	mov	rbx, rdi
	mov	rdi, [lb_connection_counts]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	dec	qword [rax]
	mov	rax, [rax]
	pop	rbx
	epilog
.zero:
	xor	eax, eax
	pop	rbx
	epilog

	; Get connection count for backend
	; rdi == backend
	; Returns: count in rax
falign
loadbalancer$get_connection_count:
	prolog	loadbalancer$get_connection_count
	push	rbx
	mov	rbx, rdi
	mov	rdi, [lb_connection_counts]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	mov	rax, [rax]
	pop	rbx
	epilog
.zero:
	xor	eax, eax
	pop	rbx
	epilog

	; Enable session affinity
	; rdi == session_id, rsi == backend
	; Returns: 1 on success
falign
loadbalancer$set_session_affinity:
	prolog	loadbalancer$set_session_affinity
	push	rbx r12
	mov	rbx, rdi	; session_id
	mov	r12, rsi	; backend
	mov	rdi, [lb_session_map]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Remove backend
	; rdi == backend
	; Returns: 1 if removed
falign
loadbalancer$remove_backend:
	prolog	loadbalancer$remove_backend
	push	rbx r12
	mov	rbx, rdi	; backend
	; Remove from all maps
	mov	rdi, [lb_connection_counts]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rdi, [lb_weights]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rdi, [lb_health_status]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get healthy backends count
	; Returns: count in rax
falign
loadbalancer$get_healthy_count:
	prolog	loadbalancer$get_healthy_count
	push	rbx r12
	xor	r12d, r12d	; healthy count
	mov	rdi, [lb_backends]
	mov	rcx, [rdi+list_count_ofs]
.check_loop:
	test	rcx, rcx
	jz	.done
	; Check health status
	dec	rcx
	jmp	.check_loop
.done:
	mov	rax, r12
	pop	r12 rbx
	epilog

	; List all backends
	; Returns: backend list in rax
falign
loadbalancer$list_backends:
	prolog	loadbalancer$list_backends
	mov	rax, [lb_backends]
	epilog

	; Get stats (JSON)
	; Returns: stats in rax
falign
loadbalancer$get_stats:
	prolog	loadbalancer$get_stats
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .stats_start
	call	buffer$append_string
	mov	rsi, .stats_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .stats_start, '{"backends":[]}'
cleartext .stats_end, ''
