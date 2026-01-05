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
	; prometheus_exporter.inc: Prometheus metrics exporter
	;

globals
{
	prometheus_enabled		dq	1	; bool: enable Prometheus export
	prometheus_port			dq	9090	; metrics port
	prometheus_path			dq	0	; /metrics endpoint
	prometheus_metrics		dq	0	; map of metric definitions
	prometheus_counters		dq	0	; counter values
	prometheus_gauges		dq	0	; gauge values
	prometheus_histograms		dq	0	; histogram buckets
	prometheus_summaries		dq	0	; summary quantiles
	prometheus_job_name		dq	0	; job label
	prometheus_instance_name	dq	0	; instance label
}

	; Initialize Prometheus exporter
	; rdi == port number
	; Returns: 1 on success
falign
prometheus_exporter$init:
	prolog	prometheus_exporter$init
	mov	[prometheus_port], rdi
	cmp	qword [prometheus_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[prometheus_metrics], rax
	call	unsignedmap$new
	mov	[prometheus_counters], rax
	call	unsignedmap$new
	mov	[prometheus_gauges], rax
	call	unsignedmap$new
	mov	[prometheus_histograms], rax
.skip:
	mov	rax, 1
	epilog

	; Register counter metric
	; rdi == metric name, rsi == help text, rdx == labels
	; Returns: 1 on success
falign
prometheus_exporter$register_counter:
	prolog	prometheus_exporter$register_counter
	push	rbx r12 r13
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; help text
	mov	r13, rdx	; labels
	mov	rdi, [prometheus_metrics]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	; Initialize counter value
	mov	rdi, [prometheus_counters]
	mov	rsi, rbx
	mov	rdx, 0
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Register gauge metric
	; rdi == metric name, rsi == help text, rdx == initial value
	; Returns: 1 on success
falign
prometheus_exporter$register_gauge:
	prolog	prometheus_exporter$register_gauge
	push	rbx r12 r13
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; help text
	mov	r13, rdx	; initial value
	mov	rdi, [prometheus_metrics]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, [prometheus_gauges]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Register histogram metric
	; rdi == metric name, rsi == help text, rdx == bucket boundaries
	; Returns: 1 on success
falign
prometheus_exporter$register_histogram:
	prolog	prometheus_exporter$register_histogram
	push	rbx r12 r13
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; help text
	mov	r13, rdx	; buckets
	mov	rdi, [prometheus_metrics]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, [prometheus_histograms]
	mov	rsi, rbx
	call	list$new
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Increment counter
	; rdi == metric name, rsi == value (optional: labels)
	; Returns: new value in rax
falign
prometheus_exporter$counter_inc:
	prolog	prometheus_exporter$counter_inc
	push	rbx r12
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; value
	test	r12, r12
	jnz	.has_value
	mov	r12, 1
.has_value:
	mov	rdi, [prometheus_counters]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	add	[rax], r12
	mov	rax, [rax]
	pop	r12 rbx
	epilog
.not_found:
	mov	rax, r12
	pop	r12 rbx
	epilog

	; Set gauge value
	; rdi == metric name, rsi == value
	; Returns: 1 on success
falign
prometheus_exporter$gauge_set:
	prolog	prometheus_exporter$gauge_set
	push	rbx r12
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; value
	mov	rdi, [prometheus_gauges]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Observe histogram value
	; rdi == metric name, rsi == value
	; Returns: 1 on success
falign
prometheus_exporter$histogram_observe:
	prolog	prometheus_exporter$histogram_observe
	push	rbx r12
	mov	rbx, rdi	; metric name
	mov	r12, rsi	; value
	mov	rdi, [prometheus_histograms]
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
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Export metrics in Prometheus format
	; Returns: Prometheus text format in rax
falign
prometheus_exporter$export:
	prolog	prometheus_exporter$export
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .prom_header
	call	buffer$append_string
	; Add TYPE and HELP comments
	mov	rsi, .prom_counter_type
	call	buffer$append_string
	; Add metric values
	mov	rsi, [prometheus_counters]
	test	rsi, rsi
	jz	.skip_counters
	; Iterate counters
.skip_counters:
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .prom_header, '# HELP rwasa_requests_total Request counter'
cleartext .prom_counter_type, '# TYPE rwasa_requests_total counter'

	; Set job name
	; rdi == job name
falign
prometheus_exporter$set_job:
	prolog	prometheus_exporter$set_job
	mov	[prometheus_job_name], rdi
	epilog

	; Set instance name
	; rdi == instance name
falign
prometheus_exporter$set_instance:
	prolog	prometheus_exporter$set_instance
	mov	[prometheus_instance_name], rdi
	epilog

	; Get metric value
	; rdi == metric name
	; Returns: value in rax
falign
prometheus_exporter$get_counter:
	prolog	prometheus_exporter$get_counter
	mov	r12, rdi
	mov	rdi, [prometheus_counters]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	mov	rax, [rax]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Get gauge value
	; rdi == metric name
	; Returns: value in rax
falign
prometheus_exporter$get_gauge:
	prolog	prometheus_exporter$get_gauge
	mov	r12, rdi
	mov	rdi, [prometheus_gauges]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	mov	rax, [rax]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Clear metrics
falign
prometheus_exporter$clear:
	prolog	prometheus_exporter$clear
	mov	rdi, [prometheus_counters]
	call	unsignedmap$clear
	mov	rdi, [prometheus_gauges]
	call	unsignedmap$clear
	mov	rdi, [prometheus_histograms]
	call	unsignedmap$clear
	epilog
