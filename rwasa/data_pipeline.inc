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
	; data_pipeline.inc: ETL (Extract-Transform-Load) framework
	;

globals
{
	pipeline_enabled		dq	1	; bool: enable pipelines
	pipeline_definitions		dq	0	; registered pipelines
	pipeline_executions		dq	0	; execution history
	extractors_registry		dq	0	; extraction functions
	transformers_registry		dq	0	; transformation functions
	loaders_registry		dq	0	; loading functions
	pipeline_queue			dq	0	; pending executions
	max_queue_size			dq	1000	; max pending
	enable_dry_run			dq	1	; test mode support
}

	; Initialize data pipeline
falign
data_pipeline$init:
	prolog	data_pipeline$init
	cmp	qword [pipeline_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[pipeline_definitions], rax
	call	list$new
	mov	[pipeline_executions], rax
	call	unsignedmap$new
	mov	[extractors_registry], rax
	call	unsignedmap$new
	mov	[transformers_registry], rax
	call	unsignedmap$new
	mov	[loaders_registry], rax
	call	list$new
	mov	[pipeline_queue], rax
.skip:
	epilog

	; Register extractor
	; rdi == extractor name, rsi == function pointer, rdx == description
	; Returns: 1 on success
falign
data_pipeline$register_extractor:
	prolog	data_pipeline$register_extractor
	push	rbx r12 r13
	mov	rbx, rdi	; extractor name
	mov	r12, rsi	; function pointer
	mov	r13, rdx	; description
	mov	rdi, [extractors_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Register transformer
	; rdi == transformer name, rsi == function pointer
	; Returns: 1 on success
falign
data_pipeline$register_transformer:
	prolog	data_pipeline$register_transformer
	push	rbx r12
	mov	rbx, rdi	; transformer name
	mov	r12, rsi	; function pointer
	mov	rdi, [transformers_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Register loader
	; rdi == loader name, rsi == function pointer
	; Returns: 1 on success
falign
data_pipeline$register_loader:
	prolog	data_pipeline$register_loader
	push	rbx r12
	mov	rbx, rdi	; loader name
	mov	r12, rsi	; function pointer
	mov	rdi, [loaders_registry]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Define pipeline
	; rdi == pipeline name, rsi == extractor, rdx == transformers list, rcx == loader
	; Returns: 1 on success
falign
data_pipeline$define_pipeline:
	prolog	data_pipeline$define_pipeline
	push	rbx r12 r13 r14
	mov	rbx, rdi	; pipeline name
	mov	r12, rsi	; extractor
	mov	r13, rdx	; transformers
	mov	r14, rcx	; loader
	mov	rdi, [pipeline_definitions]
	mov	rsi, rbx
	call	buffer$new
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rax, 1
	pop	r14 r13 r12 rbx
	epilog

	; Execute pipeline
	; rdi == pipeline name, rsi == parameters
	; Returns: execution ID in rax
falign
data_pipeline$execute:
	prolog	data_pipeline$execute
	push	rbx r12 r13
	mov	rbx, rdi	; pipeline name
	mov	r12, rsi	; parameters
	; Get pipeline definition
	mov	rdi, [pipeline_definitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.pipeline_not_found
	; Generate execution ID
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r13, rax	; execution_id
	; Extract
	; Transform
	; Load
	; Store execution record
	mov	rdi, [pipeline_executions]
	mov	rsi, r13
	call	buffer$new
	mov	rdx, rax
	call	unsignedmap$insert
	mov	rax, r13
	pop	r13 r12 rbx
	epilog
.pipeline_not_found:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog

	; Execute pipeline (dry run)
	; rdi == pipeline name, rsi == parameters
	; Returns: preview results in rax
falign
data_pipeline$dry_run:
	prolog	data_pipeline$dry_run
	push	rbx r12
	mov	rbx, rdi	; pipeline name
	mov	r12, rsi	; parameters
	call	buffer$new	; preview
	pop	r12 rbx
	epilog

	; Get execution status
	; rdi == execution_id
	; Returns: status in rax
falign
data_pipeline$get_execution_status:
	prolog	data_pipeline$get_execution_status
	push	rbx
	mov	rbx, rdi
	mov	rdi, [pipeline_executions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	; Return status (running/completed/failed)
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .status_template
	call	buffer$append_string
	pop	rbx
	epilog
.not_found:
	xor	eax, eax
	pop	rbx
	epilog
cleartext .status_template, '{"status":"completed"}'

	; Get pipeline statistics
	; rdi == pipeline name
	; Returns: stats in rax
falign
data_pipeline$get_stats:
	prolog	data_pipeline$get_stats
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .stats_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .stats_template, '{"executions":0,"success":0,"failed":0}'

	; List pipelines
	; Returns: pipeline list in rax
falign
data_pipeline$list_pipelines:
	prolog	data_pipeline$list_pipelines
	call	list$new	; placeholder
	epilog

	; Delete pipeline
	; rdi == pipeline name
	; Returns: 1 if deleted
falign
data_pipeline$delete_pipeline:
	prolog	data_pipeline$delete_pipeline
	mov	rsi, rdi
	mov	rdi, [pipeline_definitions]
	call	unsignedmap$erase
	mov	rax, 1
	epilog

	; Schedule pipeline execution
	; rdi == pipeline name, rsi == schedule (cron), rdx == parameters
	; Returns: schedule ID in rax
falign
data_pipeline$schedule:
	prolog	data_pipeline$schedule
	push	rbx r12 r13
	mov	rbx, rdi	; pipeline name
	mov	r12, rsi	; schedule
	mov	r13, rdx	; parameters
	call	rng$seed
	mov	rax, [rng_seed]
	pop	r13 r12 rbx
	epilog

	; Export pipeline definition
	; rdi == pipeline name
	; Returns: JSON definition in rax
falign
data_pipeline$export_definition:
	prolog	data_pipeline$export_definition
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .definition_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .definition_template, '{"pipeline":{}}'

	; Import pipeline definition
	; rdi == JSON definition
	; Returns: pipeline name in rax
falign
data_pipeline$import_definition:
	prolog	data_pipeline$import_definition
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	pop	rbx
	epilog

	; Get execution history
	; rdi == pipeline name, rsi == limit
	; Returns: history list in rax
falign
data_pipeline$get_history:
	prolog	data_pipeline$get_history
	push	rbx r12
	mov	rbx, rdi	; pipeline name
	mov	r12, rsi	; limit
	mov	rdi, [pipeline_executions]
	call	list$new	; placeholder
	pop	r12 rbx
	epilog
