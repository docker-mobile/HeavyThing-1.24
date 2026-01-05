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
	; queue.inc: Message queue system (FIFO, Priority, Delayed)
	;

globals
{
	queue_enabled			dq	0	; bool: enable queuing
	task_queues			dq	0	; map of named queues
	queue_persistence_enabled	dq	0	; persist queue to disk
	queue_max_size			dq	10000	; max items per queue
	queue_worker_threads		dq	1	; workers to process queue
	queue_retry_attempts		dq	3	; retry failed tasks
	queue_retry_delay		dq	5000	; milliseconds
	dead_letter_queue		dq	0	; queue for failed tasks
}

	; Initialize queue system
falign
queue$init:
	prolog	queue$init
	cmp	qword [queue_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[task_queues], rax
	call	list$new
	mov	[dead_letter_queue], rax
.skip:
	epilog

	; Create named queue
	; rdi == queue name, rsi == queue type (FIFO, Priority, Delayed)
	; Returns: queue handle in rax
falign
queue$create:
	prolog	queue$create
	push	rbx r12
	mov	rbx, rdi	; queue name
	mov	r12, rsi	; queue type
	call	list$new
	mov	r13, rax	; queue list
	mov	rdi, [task_queues]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, r13
	pop	r12 rbx
	epilog

	; Enqueue task
	; rdi == queue name, rsi == task data, rdx == priority
	; Returns: task ID in rax
falign
queue$enqueue:
	prolog	queue$enqueue
	push	rbx r12 r13
	mov	rbx, rdi	; queue name
	mov	r12, rsi	; task data
	mov	r13, rdx	; priority
	; get queue
	mov	rdi, [task_queues]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.queue_not_found
	mov	rdi, rax	; queue
	; check size limit
	cmp	[rdi+list_count_ofs], [queue_max_size]
	jge	.queue_full
	; create task object
	call	unsignedmap$new
	mov	r14, rax	; task
	mov	rdi, rax
	mov	rsi, .task_data_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .priority_key
	mov	rdx, r13
	call	unsignedmap$insert
	; generate task ID
	call	rdtsc$get
	mov	r15, rax	; task ID
	mov	rdi, r14
	mov	rsi, .id_key
	mov	rdx, r15
	call	unsignedmap$insert
	; add to queue
	mov	rdi, [task_queues]
	mov	rsi, rbx
	call	unsignedmap$at
	mov	rdi, rax
	mov	rsi, r14
	call	list$push_back
	mov	rax, r15
	pop	r13 r12 rbx
	epilog
.queue_not_found:
.queue_full:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
cleartext .task_data_key, 'data'
cleartext .priority_key, 'priority'
cleartext .id_key, 'id'

	; Dequeue task (FIFO)
	; rdi == queue name
	; Returns: task data in rax
falign
queue$dequeue:
	prolog	queue$dequeue
	mov	rbx, rdi
	mov	rdi, [task_queues]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.empty_queue
	mov	rdi, rax
	call	list$pop_front
	test	rax, rax
	jz	.empty_queue
	mov	rdi, rax
	mov	rsi, .task_data_key
	call	unsignedmap$at
	epilog
.empty_queue:
	xor	eax, eax
	epilog

	; Peek at front task without removing
	; rdi == queue name
	; Returns: task data in rax
falign
queue$peek:
	prolog	queue$peek
	mov	rbx, rdi
	mov	rdi, [task_queues]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.queue_not_found
	mov	rdi, rax
	mov	rsi, 1
	call	list$peek_front
	test	rax, rax
	jz	.queue_not_found
	mov	rdi, rax
	mov	rsi, .task_data_key
	call	unsignedmap$at
	epilog
.queue_not_found:
	xor	eax, eax
	epilog

	; Get queue size
	; rdi == queue name
	; Returns: size in rax
falign
queue$size:
	prolog	queue$size
	mov	rbx, rdi
	mov	rdi, [task_queues]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rax, [rax+list_count_ofs]
	epilog
.not_found:
	xor	eax, eax
	epilog

	; Clear queue
	; rdi == queue name
falign
queue$clear:
	prolog	queue$clear
	mov	rbx, rdi
	mov	rdi, [task_queues]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.skip
	call	list$clear
.skip:
	epilog

	; Enqueue with delay
	; rdi == queue name, rsi == task data, rdx == delay ms
falign
queue$enqueue_delayed:
	prolog	queue$enqueue_delayed
	push	rbx r12 r13
	mov	rbx, rdi	; queue name
	mov	r12, rsi	; task data
	mov	r13, rdx	; delay
	; create delayed task
	call	unsignedmap$new
	mov	r14, rax
	mov	rdi, rax
	mov	rsi, .data_key
	mov	rdx, r12
	call	unsignedmap$insert
	call	rdtsc$get
	mov	r15, rax
	add	r15, r13	; execute time
	mov	rdi, r14
	mov	rsi, .execute_time_key
	mov	rdx, r15
	call	unsignedmap$insert
	; add to queue
	mov	rdi, rbx
	mov	rsi, r14
	call	queue$enqueue
	pop	r13 r12 rbx
	epilog
cleartext .data_key, 'data'
cleartext .execute_time_key, 'execute_time'

	; Move failed task to dead letter queue
	; rdi == task data
falign
queue$send_to_dlq:
	prolog	queue$send_to_dlq
	mov	rsi, rdi
	mov	rdi, [dead_letter_queue]
	call	list$push_back
	epilog

	; Get dead letter queue
	; Returns: list in rax
falign
queue$get_dlq:
	prolog	queue$get_dlq
	mov	rax, [dead_letter_queue]
	epilog

	; Process queue with handler
	; rdi == queue name, rsi == handler function
	; Returns: tasks processed in rax
falign
queue$process:
	prolog	queue$process
	push	rbx r12
	mov	rbx, rdi	; queue name
	mov	r12, rsi	; handler function
	xor	r13, r13	; processed count
.process_loop:
	mov	rdi, rbx
	call	queue$dequeue
	test	rax, rax
	jz	.process_done
	; call handler
	mov	rdi, rax
	call	r12
	inc	r13
	jmp	.process_loop
.process_done:
	mov	rax, r13
	pop	r12 rbx
	epilog

	; Export queue to JSON
	; rdi == queue name
	; Returns: JSON in rax
falign
queue$export_json:
	prolog	queue$export_json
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
cleartext .json_start, '{"queue":['
cleartext .json_end, ']}'
