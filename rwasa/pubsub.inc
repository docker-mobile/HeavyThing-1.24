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
	; pubsub.inc: Publish/Subscribe messaging system
	;

globals
{
	pubsub_enabled			dq	0	; bool: enable pubsub
	pubsub_topics			dq	0	; map of topics
	pubsub_subscribers		dq	0	; map of subscribers per topic
	pubsub_message_history		dq	0	; history of published messages
	pubsub_max_history		dq	1000	; max history size
	pubsub_max_subscribers		dq	10000	; max subscribers per topic
	wildcard_subscriptions_enabled	dq	1	; allow wildcard subscriptions
}

	; Initialize pubsub
falign
pubsub$init:
	prolog	pubsub$init
	cmp	qword [pubsub_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[pubsub_topics], rax
	call	unsignedmap$new
	mov	[pubsub_subscribers], rax
	call	list$new
	mov	[pubsub_message_history], rax
.skip:
	epilog

	; Subscribe to topic
	; rdi == topic name, rsi == subscriber callback function
	; Returns: subscription ID in rax
falign
pubsub$subscribe:
	prolog	pubsub$subscribe
	push	rbx r12 r13
	mov	rbx, rdi	; topic name
	mov	r12, rsi	; callback
	; check subscriber count
	mov	rdi, [pubsub_subscribers]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.sub_list_exists
	; create new subscriber list
	call	list$new
	mov	r13, rax
	mov	rdi, [pubsub_subscribers]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	jmp	.add_subscriber
.sub_list_exists:
	mov	r13, rax
	cmp	[r13+list_count_ofs], [pubsub_max_subscribers]
	jge	.too_many
.add_subscriber:
	; create subscription object
	call	unsignedmap$new
	mov	r14, rax
	call	rdtsc$get
	mov	r15, rax	; subscription ID
	mov	rdi, r14
	mov	rsi, .sub_id_key
	mov	rdx, r15
	call	unsignedmap$insert
	mov	rdi, r14
	mov	rsi, .callback_key
	mov	rdx, r12
	call	unsignedmap$insert
	; add to subscriber list
	mov	rdi, r13
	mov	rsi, r14
	call	list$push_back
	mov	rax, r15
	pop	r13 r12 rbx
	epilog
.too_many:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
cleartext .sub_id_key, 'id'
cleartext .callback_key, 'callback'

	; Unsubscribe from topic
	; rdi == topic name, rsi == subscription ID
falign
pubsub$unsubscribe:
	prolog	pubsub$unsubscribe
	push	rbx r12
	mov	rbx, rdi	; topic name
	mov	r12, rsi	; subscription ID
	; get subscriber list
	mov	rdi, [pubsub_subscribers]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rdi, rax	; subscriber list
	; find and remove subscription
	xor	rcx, rcx
.search_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.not_found
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.search_next
	mov	rsi, .sub_id_key
	call	unsignedmap$at
	cmp	rax, r12
	jne	.search_next
	; found it, remove from list
	mov	rsi, rcx
	mov	rdi, [pubsub_subscribers]
	mov	rsi, rbx
	call	unsignedmap$at
	mov	rsi, rcx
	call	list$remove_at
.search_next:
	inc	rcx
	jmp	.search_loop
.not_found:
	pop	r12 rbx
	epilog

	; Publish message to topic
	; rdi == topic name, rsi == message data
	; Returns: subscribers notified in rax
falign
pubsub$publish:
	prolog	pubsub$publish
	push	rbx r12 r13
	mov	rbx, rdi	; topic name
	mov	r12, rsi	; message data
	; add to history
	call	unsignedmap$new
	mov	r13, rax	; message object
	mov	rdi, rax
	mov	rsi, .topic_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r13
	mov	rsi, .message_key
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rdi, [pubsub_message_history]
	mov	rsi, r13
	call	list$push_back
	; trim history
	mov	rdi, [pubsub_message_history]
	cmp	[rdi+list_count_ofs], [pubsub_max_history]
	jle	.history_ok
	call	list$pop_front
.history_ok:
	; notify subscribers
	mov	rdi, [pubsub_subscribers]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_subscribers
	mov	rdi, rax	; subscriber list
	xor	r13, r13	; notified count
	xor	rcx, rcx
.notify_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.notify_done
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.notify_next
	mov	r14, rax	; subscription
	mov	rsi, .callback_key
	call	unsignedmap$at
	test	rax, rax
	jz	.notify_next
	; call callback
	mov	r15, rax
	mov	rdi, r12	; message
	call	r15
	inc	r13
.notify_next:
	inc	rcx
	jmp	.notify_loop
.notify_done:
	mov	rax, r13
	pop	r13 r12 rbx
	epilog
.no_subscribers:
	xor	eax, eax
	pop	r13 r12 rbx
	epilog
cleartext .topic_key, 'topic'
cleartext .message_key, 'message'

	; Subscribe with wildcard (if enabled)
	; rdi == topic pattern (e.g., "user.*"), rsi == callback
	; Returns: subscription ID in rax
falign
pubsub$subscribe_wildcard:
	prolog	pubsub$subscribe_wildcard
	cmp	qword [wildcard_subscriptions_enabled], 0
	je	.disabled
	; store wildcard subscription
	push	rbx r12
	mov	rbx, rdi
	mov	r12, rsi
	call	unsignedmap$new
	mov	rdi, rax
	mov	rsi, .pattern_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, rax
	mov	rsi, .callback_key
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog
.disabled:
	xor	eax, eax
	epilog
cleartext .pattern_key, 'pattern'

	; Get message history for topic
	; rdi == topic name, rsi == limit (0 for all)
	; Returns: message list in rax
falign
pubsub$get_history:
	prolog	pubsub$get_history
	call	list$new
	; placeholder: would filter by topic and limit
	epilog

	; Get subscriber count for topic
	; rdi == topic name
	; Returns: count in rax
falign
pubsub$get_subscriber_count:
	prolog	pubsub$get_subscriber_count
	mov	rsi, rdi
	mov	rdi, [pubsub_subscribers]
	call	unsignedmap$at
	test	rax, rax
	jz	.no_topic
	mov	rax, [rax+list_count_ofs]
	epilog
.no_topic:
	xor	eax, eax
	epilog

	; Clear all subscriptions for topic
	; rdi == topic name
falign
pubsub$clear_topic:
	prolog	pubsub$clear_topic
	mov	rsi, rdi
	mov	rdi, [pubsub_subscribers]
	call	unsignedmap$erase
	epilog

	; Export pubsub state to JSON
	; Returns: JSON in rax
falign
pubsub$export_json:
	prolog	pubsub$export_json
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
cleartext .json_start, '{"pubsub":{"topics":'
cleartext .json_end, '}}'
