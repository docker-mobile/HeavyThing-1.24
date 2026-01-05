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
	; middleware.inc: Request/Response filtering middleware chain
	;

globals
{
	middleware_enabled	dq	0	; bool: enable middleware
	middleware_chain	dq	0	; list of middleware handlers
	middleware_max_chain	dq	10	; max middleware in chain
}

	; Initialize middleware system
falign
middleware$init:
	prolog	middleware$init
	cmp	qword [middleware_enabled], 0
	je	.skip
	call	list$new
	mov	[middleware_chain], rax
.skip:
	epilog

	; Add middleware handler to chain
	; rdi == handler function pointer
	; Returns: 0=fail, 1=success
falign
middleware$register:
	prolog	middleware$register
	cmp	qword [middleware_enabled], 0
	je	.fail
	mov	rbx, rdi
	mov	rdi, [middleware_chain]
	call	list$count
	cmp	rax, [middleware_max_chain]
	jge	.fail
	mov	rdi, [middleware_chain]
	mov	rsi, rbx
	call	list$push_back
	mov	rax, 1
	jmp	.done_reg
.fail:
	xor	eax, eax
.done_reg:
	epilog

	; Execute middleware chain for request
	; rdi == request buffer
	; rsi == request object (mimelike)
	; Returns: 0=stop processing, 1=continue
falign
middleware$execute_request:
	prolog	middleware$execute_request
	push	rbx r12 r13
	mov	r12, rdi	; request buffer
	mov	r13, rsi	; request object
	cmp	qword [middleware_enabled], 0
	je	.continue_chain
	mov	rdi, [middleware_chain]
	call	list$get_front
	test	rax, rax
	jz	.continue_chain
	mov	rbx, rax	; current middleware
.chain_loop:
	; call middleware with request
	mov	rdi, r12
	mov	rsi, r13
	call	rbx		; call handler
	test	eax, eax
	jz	.stop_chain	; if 0 returned, stop
	; get next middleware
	mov	rdi, [middleware_chain]
	mov	rsi, rbx
	call	list$next
	test	rax, rax
	jz	.continue_chain
	mov	rbx, rax
	jmp	.chain_loop
.stop_chain:
	xor	eax, eax
	jmp	.done_middleware
.continue_chain:
	mov	rax, 1
.done_middleware:
	pop	r13 r12 rbx
	epilog

	; Execute middleware chain for response
	; rdi == response buffer
	; rsi == request object (mimelike)
	; Returns: 0=stop processing, 1=continue
falign
middleware$execute_response:
	prolog	middleware$execute_response
	push	rbx r12 r13
	mov	r12, rdi	; response buffer
	mov	r13, rsi	; request object
	cmp	qword [middleware_enabled], 0
	je	.continue_resp
	; execute in reverse order
	mov	rdi, [middleware_chain]
	call	list$get_back
	test	rax, rax
	jz	.continue_resp
	mov	rbx, rax
.resp_chain_loop:
	; call middleware with response
	mov	rdi, r12
	mov	rsi, r13
	call	rbx
	test	eax, eax
	jz	.stop_resp	; if 0, stop processing
	; get previous middleware
	mov	rdi, [middleware_chain]
	mov	rsi, rbx
	call	list$prev
	test	rax, rax
	jz	.continue_resp
	mov	rbx, rax
	jmp	.resp_chain_loop
.stop_resp:
	xor	eax, eax
	jmp	.done_resp
.continue_resp:
	mov	rax, 1
.done_resp:
	pop	r13 r12 rbx
	epilog

	; Clear middleware chain
falign
middleware$clear:
	prolog	middleware$clear
	mov	rdi, [middleware_chain]
	call	list$clear
	epilog

	; Get middleware count
	; Returns: number of registered middleware in rax
falign
middleware$count:
	prolog	middleware$count
	mov	rdi, [middleware_chain]
	call	list$count
	epilog

	; Example: Authentication middleware
	; rdi == request buffer, rsi == request object
	; Returns: 1=continue, 0=stop with 401
falign
middleware$auth_filter:
	prolog	middleware$auth_filter
	cmp	qword [auth_enabled], 0
	je	.skip_auth_check
	; get Authorization header from request
	; for now, simple stub - always allow
	mov	rax, 1
	epilog
.skip_auth_check:
	mov	rax, 1
	epilog

	; Example: Validation middleware
	; rdi == request buffer, rsi == request object
	; Returns: 1=continue, 0=stop with 400
falign
middleware$validation_filter:
	prolog	middleware$validation_filter
	cmp	qword [validation_enabled], 0
	je	.skip_validation
	; validate request
	; for now, simple stub
	mov	rax, 1
	epilog
.skip_validation:
	mov	rax, 1
	epilog

	; Example: Rate limit middleware
	; rdi == request buffer, rsi == request object
	; Returns: 1=continue, 0=stop with 429
falign
middleware$ratelimit_filter:
	prolog	middleware$ratelimit_filter
	cmp	qword [ratelimit_enabled], 0
	je	.skip_ratelimit
	; get client IP from request
	; check rate limit
	; for now, simple stub
	mov	rax, 1
	epilog
.skip_ratelimit:
	mov	rax, 1
	epilog
