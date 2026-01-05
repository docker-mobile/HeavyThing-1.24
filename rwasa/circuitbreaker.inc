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
	; circuitbreaker.inc: Circuit Breaker pattern for resilience
	;

globals
{
	cb_enabled		dq	0	; bool: enable circuit breaker
	cb_failure_threshold	dq	5	; failures before opening
	cb_success_threshold	dq	3	; successes before closing
	cb_timeout		dq	60	; timeout in seconds for half-open
	cb_states		dq	0	; map of circuit states: 0=closed, 1=open, 2=half-open
	cb_failure_counts	dq	0	; map of failure counters
	cb_last_open_time	dq	0	; timestamp of last open
}

	; Initialize circuit breaker system
falign
circuitbreaker$init:
	prolog	circuitbreaker$init
	cmp	qword [cb_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[cb_states], rax
	call	unsignedmap$new
	mov	[cb_failure_counts], rax
.skip:
	epilog

	; Check if circuit is available
	; rdi == service name/id
	; Returns: 0 = not available, 1 = available
falign
circuitbreaker$can_request:
	prolog	circuitbreaker$can_request
	cmp	qword [cb_enabled], 0
	je	.available
	push	rdi
	mov	rdi, [cb_states]
	pop	rsi
	call	unsignedmap$at
	test	rax, rax
	jz	.available	; default to closed (available)
	cmp	rax, 1		; open state
	je	.not_available
	; half-open state - check if timeout passed
	mov	rax, [cb_last_open_time]
	mov	eax, syscall_gettimeofday
	mov	rdi, rsp
	sub	rsp, 16
	xor	esi, esi
	syscall
	mov	rax, [rsp]
	add	rsp, 16
	sub	rax, [cb_last_open_time]
	cmp	rax, [cb_timeout]
	jl	.not_available
	jmp	.available
.not_available:
	xor	eax, eax
	epilog
.available:
	mov	rax, 1
	epilog

	; Record success
	; rdi == service name/id
falign
circuitbreaker$success:
	prolog	circuitbreaker$success
	cmp	qword [cb_enabled], 0
	je	.done
	push	rdi
	; check if half-open
	mov	rdi, [cb_states]
	pop	rsi
	call	unsignedmap$at
	cmp	rax, 2		; half-open
	jne	.done
	; transition to closed
	mov	rdi, [cb_states]
	mov	rsi, [rsp]
	xor	edx, edx	; closed state
	call	unsignedmap$insert
	; reset failure count
	mov	rdi, [cb_failure_counts]
	pop	rsi
	xor	edx, edx
	call	unsignedmap$insert
.done:
	epilog

	; Record failure
	; rdi == service name/id
falign
circuitbreaker$failure:
	prolog	circuitbreaker$failure
	cmp	qword [cb_enabled], 0
	je	.done_fail
	push	rdi
	; increment failure count
	mov	rdi, [cb_failure_counts]
	pop	rsi
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_count
	xor	eax, eax
.has_count:
	inc	rax
	push	rax
	mov	rdi, [cb_failure_counts]
	mov	rsi, [rsp+8]
	pop	rdx
	call	unsignedmap$insert
	; check if should open
	cmp	rdx, [cb_failure_threshold]
	jl	.done_fail
	; open the circuit
	mov	rdi, [cb_states]
	mov	rsi, [rsp]
	mov	rdx, 1		; open state
	call	unsignedmap$insert
	; record open time
	mov	eax, syscall_gettimeofday
	mov	rdi, rsp
	sub	rsp, 16
	xor	esi, esi
	syscall
	mov	rax, [rsp]
	add	rsp, 16
	mov	[cb_last_open_time], rax
.done_fail:
	pop	rdi
	epilog

	; Transition to half-open state
	; rdi == service name/id
falign
circuitbreaker$half_open:
	prolog	circuitbreaker$half_open
	mov	rbx, rdi
	mov	rdi, [cb_states]
	mov	rsi, rbx
	mov	rdx, 2		; half-open state
	call	unsignedmap$insert
	epilog

	; Get circuit state
	; rdi == service name/id
	; Returns: 0=closed, 1=open, 2=half-open
falign
circuitbreaker$get_state:
	prolog	circuitbreaker$get_state
	mov	rdi, [cb_states]
	mov	rsi, rdi
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_state
	xor	eax, eax	; default closed
.has_state:
	epilog

	; Reset circuit
	; rdi == service name/id
falign
circuitbreaker$reset:
	prolog	circuitbreaker$reset
	push	rdi
	mov	rdi, [cb_states]
	pop	rsi
	call	unsignedmap$delete
	push	rdi
	mov	rdi, [cb_failure_counts]
	pop	rsi
	call	unsignedmap$delete
	epilog
