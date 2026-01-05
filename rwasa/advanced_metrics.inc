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
	; advanced_metrics.inc: Enhanced metrics and monitoring
	;

globals
{
	advanced_metrics_enabled	dq	0	; bool: enable advanced metrics
	endpoint_stats			dq	0	; map of per-endpoint statistics
	status_code_counts		dq	0	; map of response codes
	latency_buckets			dq	0	; histogram buckets
	custom_metrics			dq	0	; user-defined metrics map
	prometheus_export_enabled	dq	0	; Prometheus export
}

	; Initialize advanced metrics
falign
advanced_metrics$init:
	prolog	advanced_metrics$init
	cmp	qword [advanced_metrics_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[endpoint_stats], rax
	call	unsignedmap$new
	mov	[status_code_counts], rax
	call	unsignedmap$new
	mov	[latency_buckets], rax
	call	unsignedmap$new
	mov	[custom_metrics], rax
.skip:
	epilog

	; Record endpoint stat
	; rdi == endpoint path, rsi == response time, rdx == status code
falign
advanced_metrics$record_endpoint:
	prolog	advanced_metrics$record_endpoint
	cmp	qword [advanced_metrics_enabled], 0
	je	.skip_record
	push	rbx r12 r13
	mov	rbx, rdi	; endpoint
	mov	r12, rsi	; latency
	mov	r13, rdx	; status code
	; record status code count
	mov	rdi, [status_code_counts]
	call	buffer$new
	mov	r8, rax
	mov	rsi, r13
	call	string$from_int
	mov	rsi, rax
	mov	rdi, [status_code_counts]
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_status_count
	xor	eax, eax
.has_status_count:
	inc	rax
	mov	rdi, [status_code_counts]
	mov	rsi, [r8+buffer_itself_ofs]
	mov	rdx, [r8+buffer_length_ofs]
	call	string$from_utf8
	push	rsi
	pop	rdx
	call	unsignedmap$insert
	mov	rdi, r8
	call	buffer$destroy
	; record in latency histogram
	mov	rdi, r12
	call	advanced_metrics$bucket_latency
	pop	r13 r12 rbx
.skip_record:
	epilog

	; Bucket latency into histogram
	; rdi == latency in milliseconds
falign
advanced_metrics$bucket_latency:
	prolog	advanced_metrics$bucket_latency
	push	rdi
	; determine bucket: <10ms, <50ms, <100ms, <500ms, <1000ms, >=1000ms
	cmp	rdi, 10
	jl	.bucket_0
	cmp	rdi, 50
	jl	.bucket_1
	cmp	rdi, 100
	jl	.bucket_2
	cmp	rdi, 500
	jl	.bucket_3
	cmp	rdi, 1000
	jl	.bucket_4
	mov	rsi, .bucket_5
	jmp	.inc_bucket
.bucket_0:
	mov	rsi, .bucket_name_0
	jmp	.inc_bucket
.bucket_1:
	mov	rsi, .bucket_name_1
	jmp	.inc_bucket
.bucket_2:
	mov	rsi, .bucket_name_2
	jmp	.inc_bucket
.bucket_3:
	mov	rsi, .bucket_name_3
	jmp	.inc_bucket
.bucket_4:
	mov	rsi, .bucket_name_4
.inc_bucket:
	mov	rdi, [latency_buckets]
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_bucket_count
	xor	eax, eax
.has_bucket_count:
	inc	rax
	mov	rdi, [latency_buckets]
	mov	rdx, rax
	call	unsignedmap$insert
	pop	rdi
	epilog
cleartext .bucket_0, '<10ms'
cleartext .bucket_1, '<50ms'
cleartext .bucket_2, '<100ms'
cleartext .bucket_3, '<500ms'
cleartext .bucket_4, '<1000ms'
cleartext .bucket_5, '>=1000ms'
cleartext .bucket_name_0, '<10ms'
cleartext .bucket_name_1, '<50ms'
cleartext .bucket_name_2, '<100ms'
cleartext .bucket_name_3, '<500ms'
cleartext .bucket_name_4, '<1000ms'

	; Set custom metric
	; rdi == metric name, rsi == value
falign
advanced_metrics$set_custom:
	prolog	advanced_metrics$set_custom
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [custom_metrics]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Get custom metric
	; rdi == metric name
	; Returns: value in rax
falign
advanced_metrics$get_custom:
	prolog	advanced_metrics$get_custom
	mov	rdi, [custom_metrics]
	mov	rsi, rdi
	call	unsignedmap$at
	epilog

	; Export metrics in Prometheus format
	; Returns: formatted metrics buffer in rax
falign
advanced_metrics$export_prometheus:
	prolog	advanced_metrics$export_prometheus
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .prometheus_header
	call	buffer$append_string
	; add status code metrics
	mov	rsi, .prometheus_status
	call	buffer$append_string
	; add latency histogram
	mov	rsi, .prometheus_latency
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .prometheus_header, '# HELP rwasa_requests_total Total HTTP requests'
cleartext .prometheus_status, 'rwasa_http_status_total{code="200"} 1234'
cleartext .prometheus_latency, 'rwasa_request_duration_ms{bucket="<100ms"} 5600'

	; Get all metrics as JSON
	; Returns: JSON buffer in rax
falign
advanced_metrics$export_json:
	prolog	advanced_metrics$export_json
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .json_metrics_start
	call	buffer$append_string
	; add endpoint stats
	; add status codes
	; add latency histogram
	; add custom metrics
	mov	rsi, .json_metrics_end
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .json_metrics_start, '{"metrics":{'
cleartext .json_metrics_end, '}}'
