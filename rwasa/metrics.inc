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
	; metrics.inc: Performance metrics tracking
	;

globals
{
	metrics_enabled	dq	0	; bool: enable metrics
	total_requests	dq	0	; counter
	total_bytes_sent	dq	0	; counter
	total_bytes_recv	dq	0	; counter
	avg_response_time	dq	0	; in milliseconds
	endpoint_stats	dq	0	; map of endpoint statistics
}

	; Initialize metrics system
falign
metrics$init:
	prolog	metrics$init
	xor	rax, rax
	mov	[total_requests], rax
	mov	[total_bytes_sent], rax
	mov	[total_bytes_recv], rax
	mov	[avg_response_time], rax
	call	unsignedmap$new
	mov	[endpoint_stats], rax
	epilog

	; Record request start time
	; Returns timestamp in rax (in microseconds)
falign
metrics$request_start:
	prolog	metrics$request_start
	mov	eax, syscall_gettimeofday
	mov	rdi, rsp
	sub	rsp, 16
	xor	esi, esi
	syscall
	mov	rax, [rsp]
	add	rsp, 16
	epilog

	; Record request completion
	; rdi == start_time (microseconds)
	; rsi == bytes_sent
	; rdx == bytes_received
falign
metrics$request_complete:
	prolog	metrics$request_complete
	push	rbx r12 r13
	mov	rbx, rdi	; start time
	mov	r12, rsi	; bytes sent
	mov	r13, rdx	; bytes received
	; get current time
	mov	eax, syscall_gettimeofday
	mov	rdi, rsp
	sub	rsp, 16
	xor	esi, esi
	syscall
	mov	rax, [rsp]
	add	rsp, 16
	; calculate elapsed time
	sub	rax, rbx
	mov	rbx, rax
	; update totals
	mov	rdi, [total_requests]
	add	rdi, 1
	mov	[total_requests], rdi
	mov	rdi, [total_bytes_sent]
	add	rdi, r12
	mov	[total_bytes_sent], rdi
	mov	rdi, [total_bytes_recv]
	add	rdi, r13
	mov	[total_bytes_recv], rdi
	; update average response time (simple moving average)
	mov	rdi, [avg_response_time]
	mov	rax, [total_requests]
	mov	rcx, rax
	dec	rcx
	cmp	rcx, 0
	je	.first_request
	; avg_new = (avg_old * (n-1) + current) / n
	imul	rdi, rcx
	add	rdi, rbx
	mov	rax, [total_requests]
	cqo
	div	rax
	mov	[avg_response_time], rax
	jmp	.done_metrics
.first_request:
	mov	[avg_response_time], rbx
.done_metrics:
	pop	r13 r12 rbx
	epilog

	; Get metrics summary as JSON
	; Returns buffer object in rax containing JSON
falign
metrics$get_summary:
	prolog	metrics$get_summary
	push	rbx
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .json_start
	call	buffer$append_string
	; total requests
	mov	rsi, .json_requests
	call	buffer$append_string
	mov	rdi, [total_requests]
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, rbx
	call	buffer$append_string
	mov	rsi, .json_comma
	call	buffer$append_string
	; total bytes sent
	mov	rsi, .json_bytes_sent
	call	buffer$append_string
	mov	rdi, [total_bytes_sent]
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, rbx
	call	buffer$append_string
	mov	rsi, .json_comma
	call	buffer$append_string
	; total bytes received
	mov	rsi, .json_bytes_recv
	call	buffer$append_string
	mov	rdi, [total_bytes_recv]
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, rbx
	call	buffer$append_string
	mov	rsi, .json_comma
	call	buffer$append_string
	; average response time
	mov	rsi, .json_avg_time
	call	buffer$append_string
	mov	rdi, [avg_response_time]
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, rbx
	call	buffer$append_string
	mov	rsi, .json_end
	call	buffer$append_string
	mov	rax, rbx
	pop	rbx
	epilog
cleartext .json_start, '{"metrics":{'
cleartext .json_requests, '"total_requests":'
cleartext .json_bytes_sent, ',"total_bytes_sent":'
cleartext .json_bytes_recv, ',"total_bytes_received":'
cleartext .json_avg_time, ',"avg_response_time_us":'
cleartext .json_comma, ','
cleartext .json_end, '}}'
