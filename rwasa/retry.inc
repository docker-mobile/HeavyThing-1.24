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
	; retry.inc: Retry logic with exponential backoff
	;

globals
{
	retry_enabled		dq	0	; bool: enable retries
	retry_max_attempts	dq	3	; max retry attempts
	retry_initial_delay	dq	100	; initial delay in ms
	retry_max_delay		dq	10000	; max delay in ms
	retry_backoff_factor	dq	2	; exponential backoff multiplier
}

	; Initialize retry system
falign
retry$init:
	prolog	retry$init
	; just verify config is set
	cmp	qword [retry_enabled], 0
	epilog

	; Execute operation with retries
	; rdi == operation function pointer
	; rsi == arguments to pass to operation
	; Returns: result in rax
falign
retry$execute:
	prolog	retry$execute
	push	rbx r12 r13
	mov	rbx, rdi	; operation function
	mov	r12, rsi	; arguments
	xor	r13d, r13d	; attempt counter
.retry_loop:
	; call operation
	mov	rdi, r12
	call	rbx
	test	rax, rax
	jnz	.success		; success if rax != 0
	; check if should retry
	inc	r13d
	cmp	r13d, [retry_max_attempts]
	jge	.max_retries
	; calculate backoff delay
	mov	rax, [retry_initial_delay]
	mov	rcx, r13d
	dec	rcx
.calc_backoff:
	cmp	rcx, 0
	je	.backoff_done
	mov	rdx, [retry_backoff_factor]
	imul	rax, rdx
	cmp	rax, [retry_max_delay]
	jle	.backoff_ok
	mov	rax, [retry_max_delay]
.backoff_ok:
	dec	rcx
	jmp	.calc_backoff
.backoff_done:
	; sleep for delay milliseconds
	mov	rdi, rax
	call	sleeps$millisleep
	jmp	.retry_loop
.success:
	pop	r13 r12 rbx
	epilog
.max_retries:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Exponential backoff calculation
	; rdi == current attempt (1-based)
	; Returns: delay in milliseconds in rax
falign
retry$calculate_backoff:
	prolog	retry$calculate_backoff
	mov	rax, [retry_initial_delay]
	cmp	rdi, 1
	je	.done_calc
	mov	rcx, rdi
	dec	rcx
.calc_loop:
	cmp	rcx, 0
	je	.done_calc
	mov	rdx, [retry_backoff_factor]
	imul	rax, rdx
	cmp	rax, [retry_max_delay]
	jle	.within_limit
	mov	rax, [retry_max_delay]
.within_limit:
	dec	rcx
	jmp	.calc_loop
.done_calc:
	epilog

	; Add jitter to delay (randomize)
	; rdi == base delay in milliseconds
	; Returns: delay with jitter in rax
falign
retry$add_jitter:
	prolog	retry$add_jitter
	push	rdi
	; generate random percentage 0-10%
	call	rng$gen
	mov	rcx, 100
	xor	edx, edx
	div	rcx
	mov	rcx, rax
	mov	rax, rdx	; remainder 0-99
	mov	rdx, 10
	imul	rax, rdx	; 0-990, so 0-9.9%
	mov	rdx, 100
	cqo
	div	rdx
	pop	rdi
	add	rax, rdi
	epilog

	; Reset retry counter
	; No arguments, just a stub for state management
falign
retry$reset:
	prolog	retry$reset
	epilog
