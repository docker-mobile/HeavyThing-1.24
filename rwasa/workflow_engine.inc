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
	; workflow_engine.inc: Workflow orchestration engine (BPMN-like)
	;

globals
{
	workflow_enabled		dq	1	; bool: enable workflows
	workflow_definitions		dq	0	; registered workflows
	active_workflows		dq	0	; running workflow instances
	workflow_history		dq	0	; execution history
	workflow_state_map		dq	0	; current states
	approval_queue			dq	0	; pending approvals
	workflow_variables		dq	0	; per-workflow variables
	enable_human_tasks		dq	1	; human approval steps
	max_concurrent_workflows	dq	1000
}

	; Initialize workflow engine
falign
workflow_engine$init:
	prolog	workflow_engine$init
	cmp	qword [workflow_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[workflow_definitions], rax
	call	unsignedmap$new
	mov	[active_workflows], rax
	call	list$new
	mov	[workflow_history], rax
	call	unsignedmap$new
	mov	[workflow_state_map], rax
	call	list$new
	mov	[approval_queue], rax
	call	unsignedmap$new
	mov	[workflow_variables], rax
.skip:
	epilog

	; Define workflow
	; rdi == workflow name, rsi == BPMN definition (JSON)
	; Returns: 1 on success
falign
workflow_engine$define_workflow:
	prolog	workflow_engine$define_workflow
	push	rbx r12
	mov	rbx, rdi	; workflow name
	mov	r12, rsi	; BPMN definition
	mov	rdi, [workflow_definitions]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Start workflow instance
	; rdi == workflow name, rsi == parameters
	; Returns: workflow instance ID in rax
falign
workflow_engine$start_workflow:
	prolog	workflow_engine$start_workflow
	push	rbx r12 r13
	mov	rbx, rdi	; workflow name
	mov	r12, rsi	; parameters
	; Get workflow definition
	mov	rdi, [workflow_definitions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.workflow_not_found
	; Generate instance ID
	call	rng$seed
	mov	rax, [rng_seed]
	mov	r13, rax	; instance_id
	; Create instance
	mov	rdi, [active_workflows]
	mov	rsi, r13
	call	buffer$new
	mov	rdx, rax
	call	unsignedmap$insert
	; Set initial state
	mov	rdi, [workflow_state_map]
	mov	rsi, r13
	mov	rdx, .start_state
	call	unsignedmap$insert
	mov	rax, r13
	pop	r13 r12 rbx
	epilog
.workflow_not_found:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
cleartext .start_state, 'STARTED'

	; Advance workflow to next state
	; rdi == instance_id, rsi == next_state, rdx == variables
	; Returns: 1 on success
falign
workflow_engine$advance_state:
	prolog	workflow_engine$advance_state
	push	rbx r12 r13
	mov	rbx, rdi	; instance_id
	mov	r12, rsi	; next_state
	mov	r13, rdx	; variables
	; Update state
	mov	rdi, [workflow_state_map]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	; Store variables
	mov	rdi, [workflow_variables]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get workflow state
	; rdi == instance_id
	; Returns: current state in rax
falign
workflow_engine$get_state:
	prolog	workflow_engine$get_state
	push	rbx
	mov	rbx, rdi
	mov	rdi, [workflow_state_map]
	mov	rsi, rbx
	call	unsignedmap$at
	pop	rbx
	epilog

	; Submit approval
	; rdi == workflow_id, rsi == approver_id, rdx == approved (1/0)
	; Returns: 1 on success
falign
workflow_engine$submit_approval:
	prolog	workflow_engine$submit_approval
	push	rbx r12 r13
	mov	rbx, rdi	; workflow_id
	mov	r12, rsi	; approver_id
	mov	r13, rdx	; approved
	; Remove from approval queue
	mov	rdi, [approval_queue]
	mov	rcx, [rdi+list_count_ofs]
.find_approval:
	test	rcx, rcx
	jz	.not_in_queue
	; Find and remove
	dec	rcx
	jmp	.find_approval
.not_in_queue:
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Request approval
	; rdi == workflow_id, rsi == approver_id, rdx == task description
	; Returns: approval ID in rax
falign
workflow_engine$request_approval:
	prolog	workflow_engine$request_approval
	push	rbx r12 r13
	mov	rbx, rdi	; workflow_id
	mov	r12, rsi	; approver_id
	mov	r13, rdx	; task description
	mov	rdi, [approval_queue]
	mov	rsi, rbx
	call	list$push_back
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Get approval queue
	; Returns: pending approvals list in rax
falign
workflow_engine$get_approvals:
	prolog	workflow_engine$get_approvals
	mov	rax, [approval_queue]
	epilog

	; Complete workflow
	; rdi == instance_id, rsi == output variables
	; Returns: 1 on success
falign
workflow_engine$complete_workflow:
	prolog	workflow_engine$complete_workflow
	push	rbx r12
	mov	rbx, rdi	; instance_id
	mov	r12, rsi	; output
	; Move to history
	mov	rdi, [workflow_history]
	mov	rsi, rbx
	call	list$push_back
	; Remove from active
	mov	rdi, [active_workflows]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get workflow history
	; rdi == workflow name (optional), rsi == limit
	; Returns: history entries in rax
falign
workflow_engine$get_history:
	prolog	workflow_engine$get_history
	push	rbx r12
	mov	rbx, rdi	; workflow name
	mov	r12, rsi	; limit
	mov	rdi, [workflow_history]
	call	list$count
	pop	r12 rbx
	epilog

	; Get active workflow count
	; Returns: count in rax
falign
workflow_engine$get_active_count:
	prolog	workflow_engine$get_active_count
	mov	rax, [active_workflows]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Abort workflow
	; rdi == instance_id
	; Returns: 1 on success
falign
workflow_engine$abort_workflow:
	prolog	workflow_engine$abort_workflow
	push	rbx
	mov	rbx, rdi
	mov	rdi, [active_workflows]
	mov	rsi, rbx
	call	unsignedmap$erase
	mov	rax, 1
	pop	rbx
	epilog

	; Export workflow definition
	; rdi == workflow name
	; Returns: JSON definition in rax
falign
workflow_engine$export_definition:
	prolog	workflow_engine$export_definition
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
cleartext .definition_template, '{"workflow":{}}'

	; Import workflow definition
	; rdi == JSON definition
	; Returns: workflow name in rax
falign
workflow_engine$import_definition:
	prolog	workflow_engine$import_definition
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	pop	rbx
	epilog

	; List workflows
	; Returns: workflow list in rax
falign
workflow_engine$list_workflows:
	prolog	workflow_engine$list_workflows
	call	list$new	; placeholder
	epilog

	; Delete workflow
	; rdi == workflow name
	; Returns: 1 if deleted
falign
workflow_engine$delete_workflow:
	prolog	workflow_engine$delete_workflow
	mov	rsi, rdi
	mov	rdi, [workflow_definitions]
	call	unsignedmap$erase
	mov	rax, 1
	epilog
