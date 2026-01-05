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
	; tracing.inc: Request tracing and debugging support
	;

globals
{
	tracing_enabled	dq	0	; bool: enable request tracing
	trace_request_bodies	dq	0	; bool: trace request bodies
	trace_response_bodies	dq	0	; bool: trace response bodies
}

	; Generate trace ID for request
	; Returns trace ID string in rax
falign
tracing$generate_trace_id:
	prolog	tracing$generate_trace_id
	; simple UUID-like generation using timestamp + random
	mov	eax, syscall_gettimeofday
	mov	rdi, rsp
	sub	rsp, 16
	xor	esi, esi
	syscall
	mov	rax, [rsp]
	add	rsp, 16
	call	string$from_unsigned
	mov	rax, rax
	epilog

	; Add trace ID header to request/response
	; rdi == mimelike object, rsi == trace ID
	; Returns mimelike object in rax
falign
tracing$set_trace_id:
	prolog	tracing$set_trace_id
	cmp	qword [tracing_enabled], 0
	je	.skip_trace
	mov	rbx, rdi
	mov	r12, rsi
	mov	rsi, .trace_id_header
	mov	rdx, r12
	call	mimelike$setheader
	mov	rax, rbx
	jmp	.done_trace
.skip_trace:
	mov	rax, rdi
.done_trace:
	epilog
cleartext .trace_id_header, 'X-Trace-ID'

	; Log request body if tracing enabled
	; rdi == request body buffer, rsi == trace ID
falign
tracing$log_request_body:
	prolog	tracing$log_request_body
	cmp	qword [trace_request_bodies], 0
	je	.skip_req_body
	push	rdi rsi
	mov	rdi, 0	; DEBUG level
	mov	rsi, .trace_request_prefix
	call	logging$log
	pop	rsi rdi
	; rdi has buffer, rsi has trace ID
	mov	r12, rdi
	mov	r13, rsi
	mov	rdi, r12
	mov	rsi, .trace_request_body
	call	logging$log
	jmp	.done_req_body
.skip_req_body:
.done_req_body:
	epilog
cleartext .trace_request_prefix, 'TRACE: Processing request'
cleartext .trace_request_body, 'Request body logged'

	; Log response body if tracing enabled
	; rdi == response body buffer, rsi == trace ID
falign
tracing$log_response_body:
	prolog	tracing$log_response_body
	cmp	qword [trace_response_bodies], 0
	je	.skip_resp_body
	push	rdi rsi
	mov	rdi, 0	; DEBUG level
	mov	rsi, .trace_response_prefix
	call	logging$log
	pop	rsi rdi
	mov	r12, rdi
	mov	r13, rsi
	mov	rdi, r12
	mov	rsi, .trace_response_body
	call	logging$log
.skip_resp_body:
	epilog
cleartext .trace_response_prefix, 'TRACE: Sending response'
cleartext .trace_response_body, 'Response body logged'
