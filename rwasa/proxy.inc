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
	; proxy.inc: Reverse proxy support with upstream routing
	;

globals
{
	proxy_enabled	dq	0	; bool: enable reverse proxy mode
	upstream_servers	dq	0	; list of upstream server addresses
	upstream_timeout	dq	30000	; timeout in milliseconds
	load_balance_method	dq	0	; 0=round-robin, 1=least-conn
	current_upstream	dq	0	; round-robin counter
}

	; Initialize upstream server list
falign
proxy$init:
	prolog	proxy$init
	call	list$new
	mov	[upstream_servers], rax
	xor	eax, eax
	mov	[current_upstream], eax
	epilog

	; Add upstream server to routing list
	; rdi == server address (e.g., "127.0.0.1:8080")
falign
proxy$add_upstream:
	prolog	proxy$add_upstream
	mov	rsi, rdi
	call	string$copy
	mov	rsi, rax
	mov	rdi, [upstream_servers]
	call	list$push_back
	epilog

	; Get next upstream server (round-robin)
	; Returns server address in rax
falign
proxy$get_next_upstream:
	prolog	proxy$get_next_upstream
	mov	rdi, [upstream_servers]
	call	list$count
	cmp	rax, 0
	je	.no_upstreams
	mov	rbx, rax
	mov	eax, dword [current_upstream]
	mov	ecx, ebx
	xor	edx, edx
	div	ecx
	mov	[current_upstream], edx
	inc	edx
	mov	rdi, [upstream_servers]
	mov	rsi, rdx
	call	list$at
	jmp	.done_upstream
.no_upstreams:
	xor	eax, eax
.done_upstream:
	epilog

	; Forward request to upstream server
	; rdi == request buffer, rsi == upstream server address
	; Returns response buffer in rax
falign
proxy$forward_request:
	prolog	proxy$forward_request
	push	rbx r12
	mov	rbx, rdi	; request
	mov	r12, rsi	; upstream
	; create socket to upstream
	mov	eax, syscall_socket
	mov	edi, af_inet
	mov	esi, sock_stream
	xor	edx, edx
	syscall
	test	rax, rax
	jl	.forward_fail
	mov	r13, rax	; socket fd
	; in production, this would:
	; 1. parse upstream address
	; 2. connect to upstream
	; 3. send request
	; 4. receive response
	; 5. return response buffer
	; for now, return empty response
	call	buffer$new
	mov	rax, rax
	jmp	.done_forward
.forward_fail:
	xor	eax, eax
.done_forward:
	pop	r12 rbx
	epilog

	; Add X-Forwarded-For header to request
	; rdi == mimelike request object, rsi == client IP
	; Returns request object in rax
falign
proxy$add_forwarded_headers:
	prolog	proxy$add_forwarded_headers
	mov	rbx, rdi
	mov	r12, rsi
	; add X-Forwarded-For
	mov	rsi, .x_forwarded_for
	mov	rdx, r12
	call	mimelike$setheader
	; add X-Forwarded-Proto (https)
	mov	rdi, rbx
	mov	rsi, .x_forwarded_proto
	mov	rdx, .https_proto
	call	mimelike$setheader
	mov	rax, rbx
	epilog
cleartext .x_forwarded_for, 'X-Forwarded-For'
cleartext .x_forwarded_proto, 'X-Forwarded-Proto'
cleartext .https_proto, 'https'

	; Clear upstream server list
falign
proxy$clear_upstreams:
	prolog	proxy$clear_upstreams
	mov	rdi, [upstream_servers]
	call	list$clear
	epilog
