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
	; session.inc: Session management system
	;

globals
{
	session_enabled		dq	0	; bool: enable sessions
	session_timeout		dq	3600	; session timeout in seconds
	session_storage		dq	0	; map of session data
	session_cookie_name	dq	0	; e.g., "RWASA_SESSION"
	max_sessions		dq	10000	; max concurrent sessions
}

	; Initialize session system
falign
session$init:
	prolog	session$init
	cmp	qword [session_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[session_storage], rax
	mov	rdi, .default_cookie
	call	string$copy
	mov	[session_cookie_name], rax
.skip:
	epilog
cleartext .default_cookie, 'RWASA_SESSION'

	; Create new session
	; rdi == user identifier
	; Returns: session ID (uuid string) in rax
falign
session$create:
	prolog	session$create
	push	rbx r12
	mov	r12, rdi	; user id
	; generate session ID
	call	tracing$generate_trace_id
	mov	rbx, rax	; session id
	; store session data
	mov	rdi, [session_storage]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, rbx
	pop	r12 rbx
	epilog

	; Get session data
	; rdi == session ID
	; Returns: user id in rax, or 0 if expired
falign
session$get:
	prolog	session$get
	mov	rdi, [session_storage]
	mov	rsi, rdi
	call	unsignedmap$at
	epilog

	; Destroy session
	; rdi == session ID
falign
session$destroy:
	prolog	session$destroy
	push	rdi
	mov	rdi, [session_storage]
	pop	rsi
	call	unsignedmap$delete
	epilog

	; Set session attribute
	; rdi == session ID, rsi == key, rdx == value
falign
session$set_attribute:
	prolog	session$set_attribute
	push	rdi rsi rdx
	; for simplicity, use combined key: session_id:key
	call	buffer$new
	mov	r12, rax
	mov	rdi, rax
	mov	rsi, [rsp+16]	; session id
	call	buffer$append_string
	mov	rsi, .colon
	call	buffer$append_string
	mov	rsi, [rsp+8]	; key
	call	buffer$append_string
	mov	rsi, [rsp+buffer_itself_ofs]
	mov	rdx, [rsp+buffer_length_ofs]
	call	string$from_utf8
	mov	rbx, rax
	mov	rdi, [session_storage]
	mov	rsi, rbx
	mov	rdx, [rsp]	; value
	call	unsignedmap$insert
	mov	rdi, r12
	call	buffer$destroy
	add	rsp, 24
	epilog
cleartext .colon, ':'

	; Get session attribute
	; rdi == session ID, rsi == key
	; Returns: value in rax, or 0
falign
session$get_attribute:
	prolog	session$get_attribute
	push	rdi rsi
	; build combined key
	call	buffer$new
	mov	r12, rax
	mov	rdi, rax
	mov	rsi, [rsp+8]	; session id
	call	buffer$append_string
	mov	rsi, .colon2
	call	buffer$append_string
	mov	rsi, [rsp]	; key
	call	buffer$append_string
	mov	rsi, [r12+buffer_itself_ofs]
	mov	rdx, [r12+buffer_length_ofs]
	call	string$from_utf8
	mov	rbx, rax
	mov	rdi, [session_storage]
	mov	rsi, rbx
	call	unsignedmap$at
	mov	rbx, rax
	mov	rdi, r12
	call	buffer$destroy
	mov	rax, rbx
	add	rsp, 16
	epilog
cleartext .colon2, ':'

	; Clear all expired sessions
falign
session$clear_expired:
	prolog	session$clear_expired
	; in production, iterate through session_storage
	; and remove entries older than session_timeout
	; for now, just a stub
	epilog

	; Get session count
	; Returns: number of active sessions in rax
falign
session$get_count:
	prolog	session$get_count
	mov	rdi, [session_storage]
	call	list$count
	epilog
