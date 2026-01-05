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
	; healthcheck.inc: Health check endpoint implementation
	;

	; Health check endpoint handler
	; Called by webserver for /health requests
	; rdi == webserver object, rsi == request url, rdx == mimelike request object
	; Returns mimelike response object or null
falign
healthcheck$handler:
	prolog	healthcheck$handler
	push	rbx r12 r13
	; create response
	call	mimelike$new
	mov	rbx, rax	; response object
	; set HTTP 200 preface
	mov	rdi, rbx
	mov	rsi, .http_200
	call	mimelike$setpreface
	; set content type to JSON
	mov	rdi, rbx
	mov	rsi, mimelike$contenttype
	mov	rdx, mimelike$applicationjson
	call	mimelike$setheader
	; build JSON body
	call	buffer$new
	mov	r12, rax	; body buffer
	mov	rdi, rax
	mov	rsi, .json_start
	call	buffer$append_string
	; status: ok
	mov	rsi, .json_status
	call	buffer$append_string
	mov	rsi, .json_ok
	call	buffer$append_string
	mov	rsi, .json_comma
	call	buffer$append_string
	; timestamp
	mov	rsi, .json_timestamp
	call	buffer$append_string
	mov	eax, syscall_gettimeofday
	mov	rsi, rsp
	sub	rsp, 16
	xor	edx, edx
	syscall
	mov	rax, [rsp]
	add	rsp, 16
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, r12
	call	buffer$append_string
	mov	rsi, .json_comma
	call	buffer$append_string
	; active connections
	mov	rsi, .json_connections
	call	buffer$append_string
	call	lifecycle$get_active_connections
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, r12
	call	buffer$append_string
	mov	rsi, .json_comma
	call	buffer$append_string
	; metrics (if enabled)
	cmp	qword [metrics_enabled], 0
	je	.skip_metrics_health
	mov	rsi, .json_metrics
	call	buffer$append_string
	; get metric summary (simplified)
	mov	rdi, [total_requests]
	call	string$from_unsigned
	mov	rsi, rax
	mov	rdi, r12
	call	buffer$append_string
	jmp	.metrics_done
.skip_metrics_health:
	mov	rsi, .json_empty
	call	buffer$append_string
.metrics_done:
	mov	rsi, .json_end
	call	buffer$append_string
	; set response body
	mov	rdi, rbx
	mov	rsi, [r12+buffer_itself_ofs]
	mov	rdx, [r12+buffer_length_ofs]
	call	mimelike$setbody
	; free buffer
	mov	rdi, r12
	call	buffer$destroy
	; return response
	mov	rax, rbx
	pop	r13 r12 rbx
	epilog
cleartext .http_200, 'HTTP/1.1 200 OK'
cleartext .json_start, '{"status":"'
cleartext .json_status, 'status'
cleartext .json_ok, 'ok'
cleartext .json_comma, '", "'
cleartext .json_timestamp, 'timestamp":"'
cleartext .json_connections, 'active_connections":'
cleartext .json_metrics, 'metrics":'
cleartext .json_empty, '0'
cleartext .json_end, '"}'

	; Check if URL is health check request
	; rdi == request URL string
	; Returns bool in rax (1=yes, 0=no)
falign
healthcheck$is_health_request:
	prolog	healthcheck$is_health_request
	mov	rsi, .health_path
	call	string$equals
	epilog
cleartext .health_path, '/health'
