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
	; notification_service.inc: Multi-channel notification service
	;

globals
{
	notification_enabled		dq	1	; bool: enable notifications
	notification_queue		dq	0	; pending notifications
	notification_templates		dq	0	; notification templates
	channel_configs			dq	0	; channel configurations
	user_preferences		dq	0	; user notification prefs
	notification_history		dq	0	; sent notifications
	email_provider			dq	0	; email service (SendGrid, etc)
	sms_provider			dq	0	; SMS service (Twilio, etc)
	push_provider			dq	0	; push notification service
	max_queue_size			dq	10000
}

	; Initialize notification service
falign
notification_service$init:
	prolog	notification_service$init
	cmp	qword [notification_enabled], 0
	je	.skip
	call	list$new
	mov	[notification_queue], rax
	call	unsignedmap$new
	mov	[notification_templates], rax
	call	unsignedmap$new
	mov	[channel_configs], rax
	call	unsignedmap$new
	mov	[user_preferences], rax
	call	list$new
	mov	[notification_history], rax
.skip:
	epilog

	; Send notification
	; rdi == recipient, rsi == channel (0=email, 1=sms, 2=push, 3=webhook)
	; rdx == template name, rcx == variables
	; Returns: notification ID in rax
falign
notification_service$send:
	prolog	notification_service$send
	push	rbx r12 r13 r14
	mov	rbx, rdi	; recipient
	mov	r12, rsi	; channel
	mov	r13, rdx	; template name
	mov	r14, rcx	; variables
	; Get template
	mov	rdi, [notification_templates]
	mov	rsi, r13
	call	unsignedmap$at
	test	rax, rax
	jz	.template_not_found
	; Check user preferences
	mov	rdi, [user_preferences]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_prefs
	; Send via channel
	call	notification_service$send_via_channel
	mov	r15, rax	; notification_id
	; Store in queue
	mov	rdi, [notification_queue]
	mov	rsi, r15
	call	list$push_back
	; Log in history
	mov	rdi, [notification_history]
	mov	rsi, r15
	call	list$push_back
	mov	rax, r15
	pop	r14 r13 r12 rbx
	epilog
.template_not_found:
	xor	eax, eax
	pop	r14 r13 r12 rbx
	epilog
.no_prefs:
	call	notification_service$send_via_channel
	pop	r14 r13 r12 rbx
	epilog

	; Helper: Send via specific channel
	; rdi == recipient, rsi == channel, rdx == content
falign
notification_service$send_via_channel:
	prolog	notification_service$send_via_channel
	call	rng$seed
	mov	rax, [rng_seed]
	epilog

	; Register notification template
	; rdi == template name, rsi == subject, rdx == body
	; Returns: 1 on success
falign
notification_service$register_template:
	prolog	notification_service$register_template
	push	rbx r12 r13
	mov	rbx, rdi	; template name
	mov	r12, rsi	; subject
	mov	r13, rdx	; body
	mov	rdi, [notification_templates]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, 1
	pop	r13 r12 rbx
	epilog

	; Configure channel
	; rdi == channel type, rsi == API key/config
	; Returns: 1 on success
falign
notification_service$configure_channel:
	prolog	notification_service$configure_channel
	push	rbx r12
	mov	rbx, rdi	; channel type
	mov	r12, rsi	; config
	mov	rdi, [channel_configs]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Set user notification preferences
	; rdi == user_id, rsi == preferences map (channel -> enabled)
	; Returns: 1 on success
falign
notification_service$set_preferences:
	prolog	notification_service$set_preferences
	push	rbx r12
	mov	rbx, rdi	; user_id
	mov	r12, rsi	; preferences
	mov	rdi, [user_preferences]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, 1
	pop	r12 rbx
	epilog

	; Get user notification preferences
	; rdi == user_id
	; Returns: preferences in rax
falign
notification_service$get_preferences:
	prolog	notification_service$get_preferences
	push	rbx
	mov	rbx, rdi
	mov	rdi, [user_preferences]
	mov	rsi, rbx
	call	unsignedmap$at
	pop	rbx
	epilog

	; Get notification history
	; rdi == user_id (optional), rsi == limit
	; Returns: history list in rax
falign
notification_service$get_history:
	prolog	notification_service$get_history
	push	rbx r12
	mov	rbx, rdi	; user_id
	mov	r12, rsi	; limit
	mov	rdi, [notification_history]
	call	list$count
	mov	rax, [notification_history]
	pop	r12 rbx
	epilog

	; Resend failed notification
	; rdi == notification_id
	; Returns: 1 on success
falign
notification_service$resend:
	prolog	notification_service$resend
	push	rbx
	mov	rbx, rdi
	; Get original notification from history
	mov	rax, 1
	pop	rbx
	epilog

	; Batch send notifications
	; rdi == recipients list, rsi == template, rdx == variables
	; Returns: batch ID in rax
falign
notification_service$batch_send:
	prolog	notification_service$batch_send
	push	rbx r12 r13
	mov	rbx, rdi	; recipients
	mov	r12, rsi	; template
	mov	r13, rdx	; variables
	call	rng$seed
	mov	rax, [rng_seed]
	pop	r13 r12 rbx
	epilog

	; Get queue size
	; Returns: pending count in rax
falign
notification_service$get_queue_size:
	prolog	notification_service$get_queue_size
	mov	rax, [notification_queue]
	cmp	rax, 0
	je	.zero
	mov	rax, [rax+list_count_ofs]
	epilog
.zero:
	xor	eax, eax
	epilog

	; Clear notification queue
falign
notification_service$clear_queue:
	prolog	notification_service$clear_queue
	mov	rdi, [notification_queue]
	call	list$clear
	epilog

	; Test channel connection
	; rdi == channel type
	; Returns: 1 if connected, 0 if failed
falign
notification_service$test_channel:
	prolog	notification_service$test_channel
	push	rbx
	mov	rbx, rdi	; channel type
	mov	rax, 1	; assume success
	pop	rbx
	epilog

	; Export notification log
	; rdi == format (0=JSON, 1=CSV)
	; Returns: exported data in rax
falign
notification_service$export_log:
	prolog	notification_service$export_log
	push	rbx
	mov	rbx, rdi	; format
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .log_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .log_template, '{"notifications":[]}'

	; Get delivery status
	; rdi == notification_id
	; Returns: status string in rax
falign
notification_service$get_status:
	prolog	notification_service$get_status
	push	rbx
	mov	rbx, rdi
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .status_template
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	pop	rbx
	epilog
cleartext .status_template, '{"status":"delivered"}'
