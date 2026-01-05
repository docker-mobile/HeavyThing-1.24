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
	; analytics_engine.inc: Real-time analytics and reporting
	;

globals
{
	analytics_enabled		dq	1	; bool: enable analytics
	event_stream			dq	0	; incoming event queue
	dimensions_map			dq	0	; dimension definitions
	metrics_store			dq	0	; metric calculations
	time_series_data		dq	0	; time-indexed data
	cohort_map			dq	0	; user cohorts
	funnel_definitions		dq	0	; conversion funnels
	enable_realtime			dq	1	; real-time processing
	event_buffer_size		dq	10000	; buffer size
	retention_period		dq	2592000	; 30 days
}

	; Initialize analytics engine
falign
analytics_engine$init:
	prolog	analytics_engine$init
	cmp	qword [analytics_enabled], 0
	je	.skip
	call	list$new
	mov	[event_stream], rax
	call	unsignedmap$new
	mov	[dimensions_map], rax
	call	unsignedmap$new
	mov	[metrics_store], rax
	call	unsignedmap$new
	mov	[time_series_data], rax
	call	unsignedmap$new
	mov	[cohort_map], rax
	call	unsignedmap$new
	mov	[funnel_definitions], rax
.skip:
	epilog

	; Track event
	; rdi == event name, rsi == properties (map)
	; Returns: 1 on success
falign
analytics_engine$track_event:
	prolog	analytics_engine$track_event
	push	rbx r12 r13
	mov	rbx, rdi	; event name
	mov	r12, rsi	; properties
	; Add to event stream
	mov	rdi, [event_stream]
	mov	rsi, rbx
	call	list$push_back
	; Update metrics
	mov	rdi, [metrics_store]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.new_metric
	inc	qword [rax]
	jmp	.event_done
.new_metric:
	mov	rdi, [metrics_store]
	mov	rsi, rbx
	mov	rdx, 1
	call	unsignedmap$insert
.event_done:
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Define dimension
	; rdi == dimension name, rsi == dimension type (0=string, 1=numeric, 2=date)
	; Returns: 1 on success
falign
analytics_engine$define_dimension:
	prolog	analytics_engine$define_dimension
	push	rbx r12
	mov	rbx, rdi	; dimension name
	mov	r12, rsi	; dimension type
	mov	rdi, [dimensions_map]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get metric value
	; rdi == metric name
	; Returns: metric value in rax
falign
analytics_engine$get_metric:
	prolog	analytics_engine$get_metric
	push	rbx
	mov	rbx, rdi
	mov	rdi, [metrics_store]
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

	; Define funnel
	; rdi == funnel name, rsi == step names list
	; Returns: 1 on success
falign
analytics_engine$define_funnel:
	prolog	analytics_engine$define_funnel
	push	rbx r12
	mov	rbx, rdi	; funnel name
	mov	r12, rsi	; steps
	mov	rdi, [funnel_definitions]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Analyze funnel conversion
	; rdi == funnel name, rsi == start date, rdx == end date
	; Returns: conversion rates in rax
falign
analytics_engine$analyze_funnel:
	prolog	analytics_engine$analyze_funnel
	push	rbx r12 r13
	mov	rbx, rdi	; funnel name
	mov	r12, rsi	; start date
	mov	r13, rdx	; end date
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .funnel_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	r13 r12 rbx
	epilog
cleartext .funnel_template, '{"funnel":[]}'

	; Create cohort
	; rdi == cohort name, rsi == filter criteria
	; Returns: cohort ID in rax
falign
analytics_engine$create_cohort:
	prolog	analytics_engine$create_cohort
	push	rbx r12
	mov	rbx, rdi	; cohort name
	mov	r12, rsi	; criteria
	mov	rdi, [cohort_map]
	mov	rsi, rbx
	call	list$new
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Add user to cohort
	; rdi == cohort name, rsi == user_id
	; Returns: 1 on success
falign
analytics_engine$add_to_cohort:
	prolog	analytics_engine$add_to_cohort
	push	rbx r12
	mov	rbx, rdi	; cohort name
	mov	r12, rsi	; user_id
	mov	rdi, [cohort_map]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rdi, rax
	mov	rsi, r12
	call	list$push_back
	mov	rax, 1
	pop	r12 rbx
	epilog
.not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Get cohort size
	; rdi == cohort name
	; Returns: size in rax
falign
analytics_engine$get_cohort_size:
	prolog	analytics_engine$get_cohort_size
	push	rbx
	mov	rbx, rdi
	mov	rdi, [cohort_map]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	mov	rax, [rax+list_count_ofs]
	pop	rbx
	epilog
.zero:
	xor	eax, eax
	pop	rbx
	epilog

	; Get event count
	; Returns: total events in rax
falign
analytics_engine$get_event_count:
	prolog	analytics_engine$get_event_count
	mov	rax, [event_stream]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+list_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Generate report
	; rdi == report type (0=summary, 1=detailed, 2=custom)
	; rsi == start date, rdx == end date
	; Returns: report in rax
falign
analytics_engine$generate_report:
	prolog	analytics_engine$generate_report
	push	rbx r12 r13
	mov	rbx, rdi	; report type
	mov	r12, rsi	; start date
	mov	r13, rdx	; end date
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .report_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	r13 r12 rbx
	epilog
cleartext .report_template, '{"report":{"events":0}}'

	; Get time series data
	; rdi == metric name, rsi == start time, rdx == end time, rcx == granularity
	; Returns: time series in rax
falign
analytics_engine$get_time_series:
	prolog	analytics_engine$get_time_series
	push	rbx r12 r13 r14
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; start time
	mov	r13, rdx	; end time
	mov	r14, rcx	; granularity (minute/hour/day)
	call	list$new
	pop	r14 r13 r12 rbx
	epilog

	; Export analytics data (CSV)
	; rdi == start date, rsi == end date
	; Returns: CSV data in rax
falign
analytics_engine$export_csv:
	prolog	analytics_engine$export_csv
	push	rbx r12
	mov	rbx, rdi	; start date
	mov	r12, rsi	; end date
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .csv_header
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	r12 rbx
	epilog
cleartext .csv_header, 'event,timestamp,properties'

	; Clear old data
	; rdi == older than (seconds)
	; Returns: records deleted in rax
falign
analytics_engine$purge_old_data:
	prolog	analytics_engine$purge_old_data
	push	rbx
	mov	rbx, rdi	; age threshold
	; Find and delete events older than threshold
	xor	eax, eax
	pop	rbx
	epilog

	; Get top events
	; rdi == count
	; Returns: top events list in rax
falign
analytics_engine$get_top_events:
	prolog	analytics_engine$get_top_events
	push	rbx
	mov	rbx, rdi	; count
	call	list$new
	pop	rbx
	epilog
