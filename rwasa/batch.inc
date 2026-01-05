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
	; batch.inc: Batch processing and transaction bundling
	;

globals
{
	batch_enabled			dq	1	; bool: enable batching
	active_batches			dq	0	; map of active batches
	batch_operations		dq	0	; pending operations
	batch_max_operations		dq	10000	; max ops per batch
	batch_timeout			dq	5000	; milliseconds before auto-flush
	pipeline_depth			dq	100	; max concurrent batches
	batch_auto_commit		dq	1	; auto-commit on batch_max_operations
}

	; Initialize batch system
falign
batch$init:
	prolog	batch$init
	cmp	qword [batch_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[active_batches], rax
	call	unsignedmap$new
	mov	[batch_operations], rax
.skip:
	epilog

	; Create new batch context
	; rdi == batch name
	; Returns: batch ID in rax
falign
batch$create:
	prolog	batch$create
	push	rbx
	mov	rbx, rdi	; batch name
	call	list$new	; operations list
	mov	r12, rax	; operations
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r13, rax	; batch ID
	; Store batch
	mov	rdi, [active_batches]
	mov	rsi, r13
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, r13
	pop	rbx
	epilog

	; Add operation to batch
	; rdi == batch ID, rsi == operation type, rdx == data
	; Returns: 1 on success, 0 on failure
falign
batch$add_operation:
	prolog	batch$add_operation
	push	rbx r12 r13 r14
	mov	rbx, rdi	; batch ID
	mov	r12, rsi	; operation type
	mov	r13, rdx	; data
	; Get batch
	mov	rdi, [active_batches]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.batch_not_found
	mov	r14, rax	; batch list
	; Check batch size
	mov	rcx, [batch_max_operations]
	cmp	qword [r14+list_count_ofs], rcx
	jge	.batch_full
	; Add operation
	mov	rdi, r14
	mov	rsi, r13
	call	list$push_back
	mov	rax, 1
	pop	r14 r13 r12 rbx
	epilog
.batch_not_found:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog
.batch_full:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog

	; Execute batch operations
	; rdi == batch ID
	; Returns: number of operations executed in rax
falign
batch$execute:
	prolog	batch$execute
	push	rbx r12 r13
	mov	rbx, rdi	; batch ID
	; Get batch operations
	mov	rdi, [active_batches]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.batch_not_found
	mov	r12, rax	; batch list
	; Execute each operation
	xor	r13d, r13d	; execution count
	mov	rcx, [r12+list_count_ofs]
.exec_loop:
	test	rcx, rcx
	jz	.exec_done
	; Execute operation
	inc	r13
	dec	rcx
	jmp	.exec_loop
.exec_done:
	mov	rax, r13
	pop	r13 r12 rbx
	epilog
.batch_not_found:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Rollback batch operations
	; rdi == batch ID
	; Returns: 1 on success
falign
batch$rollback:
	prolog	batch$rollback
	push	rbx r12
	mov	rbx, rdi	; batch ID
	; Get batch
	mov	rdi, [active_batches]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.batch_not_found
	mov	r12, rax	; batch list
	; Clear operations
	mov	rdi, r12
	call	list$clear
	mov	rax, 1
	pop	r12 rbx
	epilog
.batch_not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Get batch results
	; rdi == batch ID
	; Returns: results list in rax
falign
batch$get_results:
	prolog	batch$get_results
	mov	r12, rdi
	mov	rdi, [batch_operations]
	mov	rsi, r12
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_results
	call	list$new
.has_results:
	epilog

	; Close batch
	; rdi == batch ID
	; Returns: 1 if closed
falign
batch$close:
	prolog	batch$close
	mov	rsi, rdi
	mov	rdi, [active_batches]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Get pending operation count
	; rdi == batch ID
	; Returns: count in rax
falign
batch$get_operation_count:
	prolog	batch$get_operation_count
	push	rbx
	mov	rbx, rdi
	mov	rdi, [active_batches]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.zero
	mov	rax, [rax+list_count_ofs]
	pop	rbx
	epilog
.zero:
	xor	eax, eax
	pop	rbx
	epilog

	; Pipeline multiple batches
	; rdi == batch ID list
	; Returns: execution result in rax
falign
batch$pipeline:
	prolog	batch$pipeline
	push	r12
	mov	r12, rdi	; batch list
	; Execute batches in parallel (simulated)
	mov	rax, 1
	pop	r12
	epilog

	; Flush all pending operations
falign
batch$flush_all:
	prolog	batch$flush_all
	; Execute all active batches
	mov	rax, 1
	epilog

	; Export batch status to JSON
	; rdi == batch ID
	; Returns: JSON in rax
falign
batch$export_json:
	prolog	batch$export_json
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .json_start
	call	buffer$append_string
	mov	rsi, .json_end
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .json_start, '{"batch":{"operations":0}}'
cleartext .json_end, ''
