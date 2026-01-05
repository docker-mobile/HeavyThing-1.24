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
	; logging.inc: Configurable logging levels (DEBUG, INFO, WARN, ERROR)
	;

globals
{
	log_level	dq	1	; 0=DEBUG, 1=INFO, 2=WARN, 3=ERROR
	debug_mode	dq	0	; bool: enable debug mode
}

	; Log a message with specified level
	; rdi == log level (0=DEBUG, 1=INFO, 2=WARN, 3=ERROR)
	; rsi == message string
falign
logging$log:
	prolog	logging$log
	push	rbx r12
	mov	ebx, edi
	mov	r12, rsi
	; check if message should be logged
	cmp	ebx, dword [log_level]
	jl	.skip
	; format timestamp
	call	buffer$new
	mov	rdi, rax
	call	string$from_int
	mov	rsi, rax
	mov	r8, rax
	call	buffer$append_string
	; add level prefix
	mov	rsi, .sep
	call	buffer$append_string
	cmp	ebx, 0
	jne	.not_debug
	mov	rsi, .debug_str
	jmp	.append_level
.not_debug:
	cmp	ebx, 1
	jne	.not_info
	mov	rsi, .info_str
	jmp	.append_level
.not_info:
	cmp	ebx, 2
	jne	.not_warn
	mov	rsi, .warn_str
	jmp	.append_level
.not_warn:
	mov	rsi, .error_str
.append_level:
	call	buffer$append_string
	mov	rsi, .sep
	call	buffer$append_string
	; add message
	mov	rsi, r12
	call	buffer$append_string
	; convert to string and log
	mov	rsi, [rax+buffer_itself_ofs]
	mov	rdx, [rax+buffer_length_ofs]
	mov	rdi, rax
	call	syslog$send
	jmp	.done
.skip:
.done:
	pop	r12 rbx
	epilog
cleartext .sep, ' | '
cleartext .debug_str, '[DEBUG]'
cleartext .info_str, '[INFO]'
cleartext .warn_str, '[WARN]'
cleartext .error_str, '[ERROR]'

	; Log request details if debug mode enabled
	; rdi == request url string
falign
logging$request:
	prolog	logging$request
	cmp	qword [debug_mode], 0
	je	.skip
	push	rdi
	mov	rsi, rdi
	mov	rdi, 0
	call	logging$log
	pop	rdi
.skip:
	epilog

	; Log response details if debug mode enabled
	; rdi == status code, rsi == response size
falign
logging$response:
	prolog	logging$response
	cmp	qword [debug_mode], 0
	je	.skip
	; log status code
	call	string$from_int
	mov	rsi, rax
	mov	rdi, 1
	call	logging$log
	pop	rdi
.skip:
	epilog
