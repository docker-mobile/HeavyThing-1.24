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
	; monitoring.inc: Monitoring and alerting system
	;

globals
{
	monitoring_enabled		dq	0	; bool: enable monitoring
	alert_rules			dq	0	; map of alert rules
	metrics_collectors		dq	0	; registered metrics collectors
	alert_handlers			dq	0	; alert notification handlers
	active_alerts			dq	0	; list of active alerts
	alert_history			dq	0	; historical alerts
	check_interval			dq	5000	; milliseconds between checks
	max_alert_history		dq	1000
}

	; Initialize monitoring
falign
monitoring$init:
	prolog	monitoring$init
	cmp	qword [monitoring_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[alert_rules], rax
	call	list$new
	mov	[metrics_collectors], rax
	call	list$new
	mov	[alert_handlers], rax
	call	list$new
	mov	[active_alerts], rax
	call	list$new
	mov	[alert_history], rax
.skip:
	epilog

	; Define alert rule
	; rdi == rule name, rsi == metric name, rdx == condition, r8 == threshold
	; r9 == severity (info, warning, critical)
falign
monitoring$add_rule:
	prolog	monitoring$add_rule
	push	rbx r12 r13 r14 r15
	mov	rbx, rdi	; rule name
	mov	r12, rsi	; metric
	mov	r13, rdx	; condition
	mov	r14, r8	; threshold
	mov	r15, r9	; severity
	call	unsignedmap$new
	mov	r10, rax	; rule object
	mov	rdi, r10
	mov	rsi, .name_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r10
	mov	rsi, .metric_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, r10
	mov	rsi, .condition_key
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rdi, r10
	mov	rsi, .threshold_key
	mov	rdx, r14
	call	unsignedmap$insert
	mov	rdi, r10
	mov	rsi, .severity_key
	mov	rdx, r15
	call	unsignedmap$insert
	; add to rules map
	mov	rdi, [alert_rules]
	mov	rsi, rbx
	mov	rdx, r10
	call	unsignedmap$insert
	pop	r15 r14 r13 r12 rbx
	epilog
cleartext .name_key, 'name'
cleartext .metric_key, 'metric'
cleartext .condition_key, 'condition'
cleartext .threshold_key, 'threshold'
cleartext .severity_key, 'severity'

	; Register metrics collector
	; rdi == collector function
falign
monitoring$register_collector:
	prolog	monitoring$register_collector
	mov	rsi, rdi
	mov	rdi, [metrics_collectors]
	call	list$push_back
	epilog

	; Register alert handler
	; rdi == handler function (for alerts)
falign
monitoring$register_alert_handler:
	prolog	monitoring$register_alert_handler
	mov	rsi, rdi
	mov	rdi, [alert_handlers]
	call	list$push_back
	epilog

	; Check all alert rules
	; Returns: number of triggered alerts in rax
falign
monitoring$check_rules:
	prolog	monitoring$check_rules
	xor	r12, r12	; alert count
	mov	rdi, [alert_rules]
	; iterate through all rules
	epilog

	; Evaluate rule condition
	; rdi == rule, rsi == metric value
	; Returns: 1 if triggered, 0 if not
falign
monitoring$evaluate_rule:
	prolog	monitoring$evaluate_rule
	push	rbx r12 r13
	mov	rbx, rdi	; rule
	mov	r12, rsi	; metric value
	; get condition and threshold
	mov	rdi, rbx
	mov	rsi, .condition_key
	call	unsignedmap$at
	mov	r13, rax	; condition
	mov	rdi, rbx
	mov	rsi, .threshold_key
	call	unsignedmap$at
	mov	r14, rax	; threshold
	; compare: condition could be >, <, >=, <=, ==, !=
	cmp	r13, .cond_greater
	je	.check_greater
	cmp	r13, .cond_less
	je	.check_less
	cmp	r13, .cond_equal
	je	.check_equal
	xor	eax, eax	; default: no trigger
	pop	r13 r12 rbx
	epilog
.check_greater:
	cmp	r12, r14
	jg	.rule_triggered
	jmp	.rule_not_triggered
.check_less:
	cmp	r12, r14
	jl	.rule_triggered
	jmp	.rule_not_triggered
.check_equal:
	cmp	r12, r14
	je	.rule_triggered
.rule_not_triggered:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
.rule_triggered:
	mov	rax, 1
	pop	r13 r12 rbx
	epilog
cleartext .cond_greater, '>'
cleartext .cond_less, '<'
cleartext .cond_equal, '=='

	; Trigger alert
	; rdi == rule name, rsi == metric value, rdx == current timestamp
falign
monitoring$trigger_alert:
	prolog	monitoring$trigger_alert
	push	rbx r12 r13
	mov	rbx, rdi	; rule name
	mov	r12, rsi	; metric value
	mov	r13, rdx	; timestamp
	call	unsignedmap$new
	mov	r14, rax	; alert object
	mov	rdi, r14
	mov	rsi, .rule_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .value_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .timestamp_key
	mov	rdx, r13
	call	unsignedmap$insert
	; add to active alerts
	mov	rdi, [active_alerts]
	mov	rsi, r14
	call	list$push_back
	; add to history
	mov	rdi, [alert_history]
	mov	rsi, r14
	call	list$push_back
	; trim history
	mov	rdi, [alert_history]
	mov	rax, [rdi+list_count_ofs]
	cmp	rax, [max_alert_history]
	jle	.history_ok
	call	list$pop_front
.history_ok:
	; call alert handlers
	mov	rdi, [alert_handlers]
	xor	rcx, rcx
.handler_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.handlers_done
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.handler_next
	mov	r15, rax	; handler function
	mov	rdi, r14	; alert
	call	r15	; call handler
.handler_next:
	inc	rcx
	jmp	.handler_loop
.handlers_done:
	pop	r13 r12 rbx
	epilog
cleartext .rule_key, 'rule'
cleartext .value_key, 'value'
cleartext .timestamp_key, 'timestamp'

	; Clear alert
	; rdi == alert ID
falign
monitoring$clear_alert:
	prolog	monitoring$clear_alert
	mov	rsi, rdi
	mov	rdi, [active_alerts]
	call	list$remove
	epilog

	; Get active alerts
	; Returns: list in rax
falign
monitoring$get_active_alerts:
	prolog	monitoring$get_active_alerts
	mov	rax, [active_alerts]
	epilog

	; Get alert history
	; rdi == limit (0 for all)
	; Returns: list in rax
falign
monitoring$get_alert_history:
	prolog	monitoring$get_alert_history
	call	list$new
	mov	rbx, rax
	mov	rdi, [alert_history]
	xor	rcx, rcx
.history_copy_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.history_copy_done
	cmp	rdi, 0
	je	.history_copy_done	; limit check
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.history_copy_next
	mov	rsi, rax
	mov	rdi, rbx
	call	list$push_back
	dec	rdi
.history_copy_next:
	inc	rcx
	jmp	.history_copy_loop
.history_copy_done:
	mov	rax, rbx
	epilog

	; Export metrics snapshot
	; Returns: JSON snapshot in rax
falign
monitoring$export_snapshot:
	prolog	monitoring$export_snapshot
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .json_start
	call	buffer$append_string
	; add metrics from collectors
	mov	rsi, .json_alerts_start
	call	buffer$append_string
	; add active alerts
	mov	rsi, .json_close
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .json_start, '{"metrics":{'
cleartext .json_alerts_start, '},"alerts":['
cleartext .json_close, ']}'

	; Set check interval
	; rdi == milliseconds
falign
monitoring$set_check_interval:
	prolog	monitoring$set_check_interval
	mov	[check_interval], rdi
	epilog

	; Get rule count
	; Returns: count in rax
falign
monitoring$get_rule_count:
	prolog	monitoring$get_rule_count
	mov	rax, [alert_rules]
	cmp	rax, 0
	je	.zero_rules
	mov	rax, [rax+unsignedmap_count_ofs]
	epilog
.zero_rules:
	xor	eax, eax
	epilog

	; Get active alert count
	; Returns: count in rax
falign
monitoring$get_active_count:
	prolog	monitoring$get_active_count
	mov	rax, [active_alerts]
	cmp	rax, 0
	je	.zero_alerts
	mov	rax, [rax+list_count_ofs]
	epilog
.zero_alerts:
	xor	eax, eax
	epilog
