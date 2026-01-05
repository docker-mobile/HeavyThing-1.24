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
	; pooling.inc: Connection pooling for keep-alive support
	;

globals
{
	connection_pool	dq	0	; list of pooled connections
	max_pool_size	dq	100	; max connections in pool
	pool_timeout	dq	30000	; timeout in milliseconds
}

	; Initialize connection pool
falign
pooling$init:
	prolog	pooling$init
	call	list$new
	mov	[connection_pool], rax
	epilog

	; Add connection to pool
	; rdi == file descriptor
	; rsi == upstream address
falign
pooling$add_to_pool:
	prolog	pooling$add_to_pool
	push	rbx r12
	mov	ebx, edi
	mov	r12, rsi
	; check pool size
	mov	rdi, [connection_pool]
	call	list$count
	cmp	rax, [max_pool_size]
	jge	.pool_full
	; create pool entry (simple: just fd and address)
	call	buffer$new
	mov	rdi, rax
	mov	rsi, r12
	call	buffer$append_string
	mov	rdi, [connection_pool]
	mov	rsi, rax
	call	list$push_back
	jmp	.done_pool
.pool_full:
	; close the connection
	mov	eax, syscall_close
	mov	edi, ebx
	syscall
.done_pool:
	pop	r12 rbx
	epilog

	; Get connection from pool
	; rdi == upstream address
	; Returns file descriptor in rax, 0 if none available
falign
pooling$get_from_pool:
	prolog	pooling$get_from_pool
	push	rbx r12
	mov	r12, rdi
	mov	rdi, [connection_pool]
	call	list$pop_front
	test	rax, rax
	jz	.not_found
	mov	rbx, rax
	mov	rdi, rbx
	mov	rsi, r12
	call	string$equals
	test	eax, eax
	jz	.not_found
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, 1	; success, return non-zero
	jmp	.done_get
.not_found:
	xor	eax, eax
.done_get:
	pop	r12 rbx
	epilog

	; Clear connection pool
falign
pooling$clear:
	prolog	pooling$clear
	mov	rdi, [connection_pool]
	call	list$clear
	epilog
