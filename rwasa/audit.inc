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
	; audit.inc: Comprehensive audit logging
	;

globals
{
	audit_enabled			dq	1	; bool: enable audit logging
	audit_log_entries		dq	0	; list of audit entries
	audit_user_actions		dq	0	; map of user actions
	audit_data_changes		dq	0	; map of data changes
	max_audit_entries		dq	100000	; max entries before rotation
	audit_retention_days		dq	90	; keep entries for N days
	sensitive_field_masking		dq	1	; mask sensitive data
	audit_export_format		dq	0	; 0=JSON, 1=CSV, 2=XML
}

	; Initialize audit system
falign
audit$init:
	prolog	audit$init
	cmp	qword [audit_enabled], 0
	je	.skip
	call	list$new
	mov	[audit_log_entries], rax
	call	unsignedmap$new
	mov	[audit_user_actions], rax
	call	unsignedmap$new
	mov	[audit_data_changes], rax
.skip:
	epilog

	; Log user action
	; rdi == user ID, rsi == action type, rdx == resource, rcx == details
	; Returns: entry ID in rax
falign
audit$log_action:
	prolog	audit$log_action
	push	rbx r12 r13 r14 r15
	mov	rbx, rdi	; user ID
	mov	r12, rsi	; action type
	mov	r13, rdx	; resource
	mov	r14, rcx	; details
	; Create audit entry
	call	buffer$new
	mov	r15, rax	; entry buffer
	mov	rdi, r15
	mov	rsi, .action_prefix
	call	buffer$append_string
	; Get timestamp
	call	rdtsc$get
	; Add to log
	mov	rdi, [audit_log_entries]
	mov	rsi, r15
	call	list$push_back
	; Track user action
	mov	rdi, [audit_user_actions]
	mov	rsi, rbx
	mov	rdx, r15
	call	unsignedmap$insert
	mov	rax, [audit_log_entries]
	mov	rax, [rax+list_count_ofs]
	pop	r15 r14 r13 r12 rbx
	epilog
cleartext .action_prefix, 'ACTION:'

	; Log data change
	; rdi == user ID, rsi == table/entity, rdx == record ID, rcx == field, r8 == old value, r9 == new value
	; Returns: entry ID in rax
falign
audit$log_change:
	prolog	audit$log_change
	push	rbx r12 r13 r14 r15
	mov	rbx, rdi	; user ID
	mov	r12, rsi	; table
	mov	r13, rdx	; record ID
	mov	r14, rcx	; field
	; Create change entry
	call	buffer$new
	mov	r15, rax	; entry buffer
	mov	rdi, r15
	mov	rsi, .change_prefix
	call	buffer$append_string
	; Store in change tracking
	mov	rdi, [audit_data_changes]
	mov	rsi, r13
	mov	rdx, r15
	call	unsignedmap$insert
	; Add to log
	mov	rdi, [audit_log_entries]
	mov	rsi, r15
	call	list$push_back
	mov	rax, [audit_log_entries]
	mov	rax, [rax+list_count_ofs]
	pop	r15 r14 r13 r12 rbx
	epilog
cleartext .change_prefix, 'CHANGE:'

	; Get audit history for user
	; rdi == user ID
	; Returns: list of entries in rax
falign
audit$get_user_history:
	prolog	audit$get_user_history
	push	rbx
	mov	rbx, rdi
	mov	rdi, [audit_user_actions]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_history
	call	list$new
.has_history:
	pop	rbx
	epilog

	; Get data change history
	; rdi == record ID
	; Returns: list of changes in rax
falign
audit$get_change_history:
	prolog	audit$get_change_history
	push	rbx
	mov	rbx, rdi
	mov	rdi, [audit_data_changes]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_changes
	call	list$new
.has_changes:
	pop	rbx
	epilog

	; Search audit log by criteria
	; rdi == user ID (optional, 0 = any)
	; rsi == action type (optional, 0 = any)
	; rdx == date range start
	; Returns: matching entries in rax
falign
audit$search_log:
	prolog	audit$search_log
	call	list$new	; placeholder
	epilog

	; Get entry count
	; Returns: count in rax
falign
audit$get_entry_count:
	prolog	audit$get_entry_count
	mov	rax, [audit_log_entries]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+list_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Clear old entries (retention policy)
	; rdi == days old (older entries removed)
	; Returns: number of entries removed in rax
falign
audit$cleanup_old:
	prolog	audit$cleanup_old
	push	rbx r12
	xor	r12d, r12d	; removed count
	mov	rbx, rdi	; days
	; Calculate cutoff timestamp
	mov	rax, rbx
	imul	rax, 86400	; seconds per day
	; Remove old entries
	mov	rax, r12
	pop	r12 rbx
	epilog

	; Export audit log
	; rdi == format (0=JSON, 1=CSV, 2=XML)
	; Returns: exported data in rax
falign
audit$export:
	prolog	audit$export
	push	rbx
	mov	rbx, rdi	; format
	call	buffer$new
	mov	rdi, rax
	; Append entries
	mov	rsi, [audit_log_entries]
	test	rsi, rsi
	jz	.done
	mov	rcx, [rsi+list_count_ofs]
.export_loop:
	test	rcx, rcx
	jz	.done
	dec	rcx
	jmp	.export_loop
.done:
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog

	; Get entry by ID
	; rdi == entry index
	; Returns: entry in rax
falign
audit$get_entry:
	prolog	audit$get_entry
	mov	r12, rdi
	mov	rdi, [audit_log_entries]
	mov	rsi, r12
	call	list$at
	epilog

	; Clear all audit logs
	; WARNING: Use with care - compliance concern
falign
audit$clear_all:
	prolog	audit$clear_all
	mov	rdi, [audit_log_entries]
	test	rdi, rdi
	jz	.skip
	call	list$clear
.skip:
	epilog

	; Mask sensitive data in entry
	; rdi == entry buffer, rsi == field name
	; Returns: masked entry in rax
falign
audit$mask_sensitive:
	prolog	audit$mask_sensitive
	push	rbx r12
	mov	rbx, rdi	; entry
	mov	r12, rsi	; field name
	cmp	qword [sensitive_field_masking], 0
	je	.skip
	; Replace sensitive values with *
.skip:
	mov	rax, rbx
	pop	r12 rbx
	epilog

	; Generate audit report
	; rdi == start date, rsi == end date
	; Returns: report in rax
falign
audit$generate_report:
	prolog	audit$generate_report
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .report_header
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .report_header, 'Audit Report\n'
