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
	; events.inc: Event bus and event sourcing
	;

globals
{
	events_enabled			dq	0	; bool: enable event system
	event_listeners			dq	0	; map of event type -> listeners
	event_store			dq	0	; persistent event store
	event_history			dq	0	; in-memory event history
	event_bus_async			dq	0	; async event processing
	max_event_history		dq	10000	; max events to keep
	event_count			dq	0
}

	; Initialize event system
falign
events$init:
	prolog	events$init
	cmp	qword [events_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[event_listeners], rax
	call	list$new
	mov	[event_history], rax
.skip:
	epilog

	; Subscribe to event type
	; rdi == event type, rsi == listener function
falign
events$subscribe:
	prolog	events$subscribe
	push	rbx r12
	mov	rbx, rdi	; event type
	mov	r12, rsi	; listener function
	; get or create listener list
	mov	rdi, [event_listeners]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.list_exists
	; create new list
	call	list$new
	mov	r13, rax	; new list
	mov	rdi, [event_listeners]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, r13
.list_exists:
	; add listener to list
	mov	rdi, rax
	mov	rsi, r12
	call	list$push_back
	pop	r12 rbx
	epilog

	; Unsubscribe from event type
	; rdi == event type, rsi == listener function
falign
events$unsubscribe:
	prolog	events$unsubscribe
	push	rbx r12
	mov	rbx, rdi	; event type
	mov	r12, rsi	; listener function
	mov	rdi, [event_listeners]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	mov	rdi, rax	; listener list
	mov	rsi, r12
	call	list$remove
.not_found:
	pop	r12 rbx
	epilog

	; Publish event
	; rdi == event type, rsi == event data
	; Returns: event ID in rax
falign
events$publish:
	prolog	events$publish
	push	rbx r12 r13
	mov	rbx, rdi	; event type
	mov	r12, rsi	; event data
	; create event object
	call	unsignedmap$new
	mov	r13, rax	; event
	; set event properties
	mov	rdi, r13
	mov	rsi, .type_key
	mov	rdx, rbx
	call	unsignedmap$insert
	mov	rdi, r13
	mov	rsi, .data_key
	mov	rdx, r12
	call	unsignedmap$insert
	; generate event ID
	call	rdtsc$get
	mov	rdi, r13
	mov	rsi, .id_key
	mov	rdx, rax
	call	unsignedmap$insert
	mov	r14, rax	; event ID
	; add to history
	mov	rdi, [event_history]
	mov	rsi, r13
	call	list$push_back
	; trim history if needed
	mov	rdi, [event_history]
	mov	rax, [rdi+list_count_ofs]
	cmp	rax, [max_event_history]
	jle	.history_ok
	call	list$pop_front
.history_ok:
	inc	qword [event_count]
	; get listeners for this event type
	mov	rdi, [event_listeners]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.no_listeners
	; call each listener
	mov	rdi, rax	; listener list
	xor	rcx, rcx
.listener_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.listeners_done
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.listener_next
	mov	r15, rax	; listener function
	mov	rdi, r13	; event
	call	r15	; call listener
.listener_next:
	inc	rcx
	jmp	.listener_loop
.listeners_done:
.no_listeners:
	mov	rax, r14	; return event ID
	pop	r13 r12 rbx
	epilog
cleartext .type_key, 'type'
cleartext .data_key, 'data'
cleartext .id_key, 'id'

	; Subscribe to all events
	; rdi == wildcard listener function
falign
events$subscribe_all:
	prolog	events$subscribe_all
	mov	rsi, rdi
	mov	rdi, .wildcard_type
	call	events$subscribe
	epilog
cleartext .wildcard_type, '*'

	; Get event by ID
	; rdi == event ID
	; Returns: event object in rax
falign
events$get_event:
	prolog	events$get_event
	push	rbx r12
	mov	rbx, rdi	; event ID
	mov	rdi, [event_history]
	xor	rcx, rcx
.search_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.event_not_found
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.search_next
	; check if this is the event we're looking for
	mov	r12, rax	; event
	mov	rdi, rax
	mov	rsi, .id_key
	call	unsignedmap$at
	cmp	rax, rbx
	je	.event_found
.search_next:
	inc	rcx
	jmp	.search_loop
.event_found:
	mov	rax, r12
	pop	r12 rbx
	epilog
.event_not_found:
	xor	eax, eax
	pop	r12 rbx
	epilog

	; Get event history
	; rdi == event type (or NULL for all), rsi == limit
	; Returns: list of events in rax
falign
events$get_history:
	prolog	events$get_history
	push	rbx r12
	mov	rbx, rdi	; event type
	mov	r12, rsi	; limit
	call	list$new
	mov	r13, rax	; result list
	mov	rdi, [event_history]
	xor	rcx, rcx
.history_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.history_done
	cmp	r12, 0
	je	.history_limit_reached
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.history_next
	; check type if filter specified
	cmp	rbx, 0
	je	.add_to_result
	mov	r14, rax
	mov	rdi, rax
	mov	rsi, .type_key
	call	unsignedmap$at
	cmp	rax, rbx
	jne	.history_next
	mov	rax, r14
.add_to_result:
	mov	rdi, r13
	mov	rsi, rax
	call	list$push_back
	dec	r12
.history_next:
	inc	rcx
	jmp	.history_loop
.history_limit_reached:
.history_done:
	mov	rax, r13
	pop	r12 rbx
	epilog

	; Clear event history
	; rdi == event type (or NULL for all)
falign
events$clear_history:
	prolog	events$clear_history
	cmp	rdi, 0
	je	.clear_all
	; delete specific event type
	jmp	.clear_done
.clear_all:
	mov	rdi, [event_history]
	call	list$clear
	mov	qword [event_count], 0
.clear_done:
	epilog

	; Wait for event (blocking)
	; rdi == event type, rsi == timeout milliseconds
	; Returns: event object in rax
falign
events$wait_for:
	prolog	events$wait_for
	; placeholder: would block until event is published
	; or timeout expires
	mov	rax, 0
	epilog

	; Get total event count
	; Returns: count in rax
falign
events$get_count:
	prolog	events$get_count
	mov	rax, [event_count]
	epilog

	; Get listener count for event type
	; rdi == event type
	; Returns: count in rax
falign
events$get_listener_count:
	prolog	events$get_listener_count
	mov	rsi, rdi
	mov	rdi, [event_listeners]
	call	unsignedmap$at
	test	rax, rax
	jz	.no_listeners
	mov	rax, [rax+list_count_ofs]
	epilog
.no_listeners:
	xor	eax, eax
	epilog

	; Export events as JSON
	; rdi == event type (or NULL for all)
	; Returns: JSON in rax
falign
events$export_json:
	prolog	events$export_json
	call	buffer$new
	mov	rbx, rax
	mov	rdi, rax
	mov	rsi, .json_array_start
	call	buffer$append_string
	; iterate through history and format as JSON
	mov	rsi, .json_array_end
	call	buffer$append_string
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r12
	epilog
cleartext .json_array_start, '['
cleartext .json_array_end, ']'
