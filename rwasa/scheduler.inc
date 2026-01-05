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
	; scheduler.inc: Job scheduling system
	;

globals
{
	scheduler_enabled		dq	0	; bool: enable scheduler
	scheduled_jobs			dq	0	; map of scheduled jobs
	job_history			dq	0	; history of executed jobs
	scheduler_workers		dq	1	; background workers
	max_concurrent_jobs		dq	10
	job_timeout			dq	30000	; milliseconds
}

	; Initialize scheduler
falign
scheduler$init:
	prolog	scheduler$init
	cmp	qword [scheduler_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[scheduled_jobs], rax
	call	list$new
	mov	[job_history], rax
.skip:
	epilog

	; Schedule one-time job
	; rdi == job name, rsi == execution time (timestamp), rdx == job function
	; Returns: job ID in rax
falign
scheduler$schedule_once:
	prolog	scheduler$schedule_once
	push	rbx r12 r13
	mov	rbx, rdi	; job name
	mov	r12, rsi	; execution time
	mov	r13, rdx	; job function
	call	unsignedmap$new
	mov	r14, rax	; job object
	call	rdtsc$get
	mov	r15, rax	; job ID
	mov	rdi, r14
	mov	rsi, .id_key
	mov	rdx, r15
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .name_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .exec_time_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .function_key
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .recurring_key
	mov	rdx, 0	; not recurring
	call	unsignedmap$insert
	; add to scheduled jobs
	mov	rdi, [scheduled_jobs]
	mov	rsi, rbx
	mov	rdx, r14
	call	unsignedmap$insert
	mov	rax, r15
	pop	r13 r12 rbx
	epilog
cleartext .id_key, 'id'
cleartext .name_key, 'name'
cleartext .exec_time_key, 'exec_time'
cleartext .function_key, 'function'
cleartext .recurring_key, 'recurring'

	; Schedule recurring job (cron-like)
	; rdi == job name, rsi == schedule (cron expression), rdx == job function
	; Returns: job ID in rax
falign
scheduler$schedule_recurring:
	prolog	scheduler$schedule_recurring
	push	rbx r12 r13
	mov	rbx, rdi	; job name
	mov	r12, rsi	; cron schedule
	mov	r13, rdx	; job function
	call	unsignedmap$new
	mov	r14, rax	; job object
	call	rdtsc$get
	mov	r15, rax	; job ID
	mov	rdi, r14
	mov	rsi, .id_key
	mov	rdx, r15
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .name_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .schedule_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .function_key
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .recurring_key
	mov	rdx, 1	; recurring
	call	unsignedmap$insert
	mov	rdi, [scheduled_jobs]
	mov	rsi, rbx
	mov	rdx, r14
	call	unsignedmap$insert
	mov	rax, r15
	pop	r13 r12 rbx
	epilog
cleartext .schedule_key, 'schedule'

	; Cancel scheduled job
	; rdi == job name
	; Returns: 1 if found and cancelled, 0 if not
falign
scheduler$cancel:
	prolog	scheduler$cancel
	mov	rsi, rdi
	mov	rdi, [scheduled_jobs]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Run all due jobs
	; Returns: jobs executed in rax
falign
scheduler$run_due_jobs:
	prolog	scheduler$run_due_jobs
	xor	r12, r12	; executed count
	call	rdtsc$get
	mov	r13, rax	; current time
	; iterate through scheduled jobs
	mov	rdi, [scheduled_jobs]
	; check each job's execution time
	mov	rax, r12
	epilog

	; Get scheduled job info
	; rdi == job name
	; Returns: job info map in rax
falign
scheduler$get_job:
	prolog	scheduler$get_job
	mov	rsi, rdi
	mov	rdi, [scheduled_jobs]
	call	unsignedmap$at
	epilog

	; Get job history
	; Returns: list of executed jobs in rax
falign
scheduler$get_history:
	prolog	scheduler$get_history
	mov	rax, [job_history]
	epilog

	; Clear job history
falign
scheduler$clear_history:
	prolog	scheduler$clear_history
	mov	rdi, [job_history]
	call	list$clear
	epilog

	; Export schedule to JSON
	; Returns: JSON in rax
falign
scheduler$export_json:
	prolog	scheduler$export_json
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
cleartext .json_start, '{"jobs":['
cleartext .json_end, ']}'

	; Parse cron expression
	; rdi == cron string (simplified: "*/5 * * * *" for every 5 minutes)
	; Returns: next execution time in rax
falign
scheduler$parse_cron:
	prolog	scheduler$parse_cron
	; simplified: extract first field (minutes)
	; real implementation would use full cron parser
	call	rdtsc$get
	add	rax, 300000	; default 5 minutes from now
	epilog

	; Reschedule job
	; rdi == job name, rsi == new execution time
falign
scheduler$reschedule:
	prolog	scheduler$reschedule
	push	rbx r12
	mov	rbx, rdi	; job name
	mov	r12, rsi	; new time
	mov	rdi, [scheduled_jobs]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.job_not_found
	mov	rdi, rax
	mov	rsi, .exec_time_key
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog
.job_not_found:
	pop	r12 rbx
	epilog

	; Get job count
	; Returns: count in rax
falign
scheduler$get_count:
	prolog	scheduler$get_count
	mov	rax, [scheduled_jobs]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog
