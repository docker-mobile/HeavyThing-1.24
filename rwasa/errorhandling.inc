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
	; errorhandling.inc: Comprehensive error handling and recovery
	;

globals
{
	error_handling_enabled	dq	0	; bool: enable error handling
	error_log_level		dq	3	; log level for errors
	error_recovery_enabled	dq	0	; bool: enable recovery
	error_handlers		dq	0	; map of error codes to handlers
	uncaught_errors		dq	0	; list of unhandled errors
}

	; Initialize error handling system
falign
errorhandling$init:
	prolog	errorhandling$init
	cmp	qword [error_handling_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[error_handlers], rax
	call	list$new
	mov	[uncaught_errors], rax
.skip:
	epilog

	; Register error handler for specific error code
	; rdi == error code, rsi == handler function pointer
falign
errorhandling$register_handler:
	prolog	errorhandling$register_handler
	mov	rbx, rdi	; error code
	mov	r12, rsi	; handler
	mov	rdi, [error_handlers]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Handle error
	; rdi == error code, rsi == error message
	; Returns: mimelike response in rax
falign
errorhandling$handle:
	prolog	errorhandling$handle
	push	rbx r12 r13
	mov	ebx, edi	; error code
	mov	r12, rsi	; error message
	; log error
	mov	rdi, [error_log_level]
	mov	rsi, r12
	call	logging$log
	; check if custom handler registered
	mov	rdi, [error_handlers]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.call_custom
	; use default handler
	mov	rdi, ebx
	mov	rsi, r12
	call	errorhandling$default_handler
	jmp	.done_error
.call_custom:
	; call custom handler
	mov	r13, rax	; save handler
	mov	rdi, ebx
	mov	rsi, r12
	call	r13
.done_error:
	pop	r13 r12 rbx
	epilog

	; Default error handler
	; rdi == error code, rsi == error message
	; Returns: mimelike response in rax
falign
errorhandling$default_handler:
	prolog	errorhandling$default_handler
	push	rbx r12
	mov	ebx, edi	; error code
	mov	r12, rsi	; error message
	; create response
	call	mimelike$new
	mov	rbx, rax
	; set HTTP status based on error code
	cmp	ebx, 400
	je	.is_400
	cmp	ebx, 401
	je	.is_401
	cmp	ebx, 403
	je	.is_403
	cmp	ebx, 404
	je	.is_404
	cmp	ebx, 429
	je	.is_429
	cmp	ebx, 500
	je	.is_500
	; default 500
	mov	rsi, .http_500
	jmp	.set_preface
.is_400:
	mov	rsi, .http_400
	jmp	.set_preface
.is_401:
	mov	rsi, .http_401
	jmp	.set_preface
.is_403:
	mov	rsi, .http_403
	jmp	.set_preface
.is_404:
	mov	rsi, .http_404
	jmp	.set_preface
.is_429:
	mov	rsi, .http_429
	jmp	.set_preface
.is_500:
	mov	rsi, .http_500
.set_preface:
	mov	rdi, rbx
	call	mimelike$setpreface
	; set content type
	mov	rdi, rbx
	mov	rsi, mimelike$contenttype
	mov	rdx, mimelike$applicationjson
	call	mimelike$setheader
	; create error body
	call	buffer$new
	mov	r13, rax
	mov	rdi, rax
	mov	rsi, .error_json_start
	call	buffer$append_string
	mov	rsi, .error_code
	call	buffer$append_string
	mov	rdi, ebx
	call	string$from_int
	mov	rsi, rax
	mov	rdi, r13
	call	buffer$append_string
	mov	rsi, .error_message
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .error_json_end
	call	buffer$append_string
	; set body
	mov	rdi, rbx
	mov	rsi, [r13+buffer_itself_ofs]
	mov	rdx, [r13+buffer_length_ofs]
	call	mimelike$setbody
	; free buffer
	mov	rdi, r13
	call	buffer$destroy
	mov	rax, rbx
	pop	r12 rbx
	epilog
cleartext .http_400, 'HTTP/1.1 400 Bad Request'
cleartext .http_401, 'HTTP/1.1 401 Unauthorized'
cleartext .http_403, 'HTTP/1.1 403 Forbidden'
cleartext .http_404, 'HTTP/1.1 404 Not Found'
cleartext .http_429, 'HTTP/1.1 429 Too Many Requests'
cleartext .http_500, 'HTTP/1.1 500 Internal Server Error'
cleartext .error_json_start, '{"error":{'
cleartext .error_code, '"code":'
cleartext .error_message, ',"message":"'
cleartext .error_json_end, '"}}'

	; Catch and log uncaught error
	; rdi == error description
falign
errorhandling$catch:
	prolog	errorhandling$catch
	push	rdi
	mov	rdi, [uncaught_errors]
	pop	rsi
	call	list$push_back
	; also log it
	mov	rdi, 3	; ERROR level
	mov	rsi, [rsp]
	call	logging$log
	epilog

	; Try-catch wrapper (conceptual)
	; For actual use, wrap function calls manually
falign
errorhandling$try:
	prolog	errorhandling$try
	; This is a conceptual function
	; In assembly, error handling is typically manual
	epilog

	; Reset error state
falign
errorhandling$reset:
	prolog	errorhandling$reset
	mov	rdi, [uncaught_errors]
	call	list$clear
	epilog

	; Get error count
	; Returns: number of uncaught errors in rax
falign
errorhandling$get_error_count:
	prolog	errorhandling$get_error_count
	mov	rdi, [uncaught_errors]
	call	list$count
	epilog
