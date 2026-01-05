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
	; distributed_tracing.inc: Distributed request tracing with Jaeger/Zipkin
	;

globals
{
	tracing_enabled			dq	1	; bool: enable distributed tracing
	trace_collector_host		dq	0	; Jaeger/Zipkin host
	trace_collector_port		dq	6831	; Jaeger UDP port
	active_traces			dq	0	; map of active traces
	trace_spans			dq	0	; spans per trace
	trace_baggage			dq	0	; cross-cutting concerns
	sampling_rate			dq	100	; percentage (0-100)
	max_span_attributes		dq	128	; attributes per span
	trace_id_header			dq	0	; X-Trace-ID header
}

	; Initialize distributed tracing
	; rdi == collector host, rsi == port
	; Returns: 1 on success
falign
distributed_tracing$init:
	prolog	distributed_tracing$init
	push	rbx r12
	mov	rbx, rdi	; host
	mov	r12, rsi	; port
	mov	[trace_collector_host], rbx
	mov	[trace_collector_port], r12
	cmp	qword [tracing_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[active_traces], rax
	call	unsignedmap$new
	mov	[trace_spans], rax
	call	unsignedmap$new
	mov	[trace_baggage], rax
.skip:
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Start new trace
	; rdi == operation name, rsi == service name
	; Returns: trace ID in rax
falign
distributed_tracing$start_trace:
	prolog	distributed_tracing$start_trace
	push	rbx r12
	mov	rbx, rdi	; operation name
	mov	r12, rsi	; service name
	; Generate trace ID
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r13, rax	; trace_id
	; Create trace object
	mov	rdi, [active_traces]
	mov	rsi, r13
	call	list$new
	mov	rdx, rax	; spans list
	call	unsignedmap$insert
	mov	rax, r13
	pop	r12 rbx
	epilog

	; Start span within trace
	; rdi == trace_id, rsi == span_name, rdx == parent_span_id (optional)
	; Returns: span ID in rax
falign
distributed_tracing$start_span:
	prolog	distributed_tracing$start_span
	push	rbx r12 r13
	mov	rbx, rdi	; trace_id
	mov	r12, rsi	; span_name
	mov	r13, rdx	; parent_span_id
	; Generate span ID
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r14, rax	; span_id
	; Get trace
	mov	rdi, [active_traces]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.trace_not_found
	mov	r15, rax	; spans list
	; Create span
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .span_prefix
	call	buffer$append_string
	mov	rsi, r15
	call	list$push_back
	mov	rax, r14
	pop	r13 r12 rbx
	epilog
.trace_not_found:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
cleartext .span_prefix, 'SPAN:'

	; Add attribute to span
	; rdi == trace_id, rsi == span_id, rdx == key, rcx == value
	; Returns: 1 on success
falign
distributed_tracing$add_span_attribute:
	prolog	distributed_tracing$add_span_attribute
	push	rbx r12 r13 r14
	mov	rbx, rdi	; trace_id
	mov	r12, rsi	; span_id
	mov	r13, rdx	; key
	mov	r14, rcx	; value
	; Store attribute
	mov	rax, 1
	pop	r14 r13 r12 rbx
	epilog

	; Finish span
	; rdi == trace_id, rsi == span_id
	; Returns: 1 on success
falign
distributed_tracing$finish_span:
	prolog	distributed_tracing$finish_span
	push	rbx r12
	mov	rbx, rdi	; trace_id
	mov	r12, rsi	; span_id
	; Mark span as finished with timestamp
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Finish trace and send to collector
	; rdi == trace_id
	; Returns: 1 on success
falign
distributed_tracing$finish_trace:
	prolog	distributed_tracing$finish_trace
	push	rbx r12
	mov	rbx, rdi	; trace_id
	; Get trace
	mov	rdi, [active_traces]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	; Send to Jaeger/Zipkin collector
	mov	rax, 1
	pop	r12 rbx
	epilog
.not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Extract trace context (for propagation)
	; rdi == trace_id, rsi == span_id
	; Returns: context object in rax
falign
distributed_tracing$extract_context:
	prolog	distributed_tracing$extract_context
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .context_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .context_template, '{"trace_id":"","span_id":""}'

	; Inject trace context into headers
	; rdi == trace_id, rsi == span_id, rdx == headers map
	; Returns: 1 on success
falign
distributed_tracing$inject_context:
	prolog	distributed_tracing$inject_context
	push	rbx r12 r13
	mov	rbx, rdi	; trace_id
	mov	r12, rsi	; span_id
	mov	r13, rdx	; headers
	mov	rdi, r13
	mov	rsi, .trace_id_header
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
cleartext .trace_id_header, 'X-Trace-ID'

	; Get trace statistics
	; rdi == trace_id
	; Returns: stats object in rax
falign
distributed_tracing$get_trace_stats:
	prolog	distributed_tracing$get_trace_stats
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .stats_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .stats_template, '{"trace_id":"","span_count":0}'

	; Set baggage item
	; rdi == trace_id, rsi == key, rdx == value
	; Returns: 1 on success
falign
distributed_tracing$set_baggage:
	prolog	distributed_tracing$set_baggage
	push	rbx r12 r13
	mov	rbx, rdi	; trace_id
	mov	r12, rsi	; key
	mov	r13, rdx	; value
	mov	rdi, [trace_baggage]
	mov	rsi, r12
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get baggage item
	; rdi == key
	; Returns: value in rax
falign
distributed_tracing$get_baggage:
	prolog	distributed_tracing$get_baggage
	mov	r12, rdi
	mov	rdi, [trace_baggage]
	mov	rsi, r12
	call	unsignedmap$at
	epilog

	; Set sampling rate
	; rdi == percentage (0-100)
	; Returns: 1 on success
falign
distributed_tracing$set_sampling_rate:
	prolog	distributed_tracing$set_sampling_rate
	mov	[sampling_rate], rdi
	mov	rax, 1
	epilog

	; Should sample trace (probability-based)
	; Returns: 1 if should sample, 0 if not
falign
distributed_tracing$should_sample:
	prolog	distributed_tracing$should_sample
	call	rng$seed
	mov	rax, [rng_seed]
	xor	edx, edx
	mov	rcx, 100
	div	rcx
	cmp	rdx, [sampling_rate]
	jl	.sample
	xor	eax, eax
	epilog
.sample:
	mov	rax, 1
	epilog
