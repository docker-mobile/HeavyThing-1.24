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
	; sse.inc: Server-Sent Events support
	;

globals
{
	sse_enabled			dq	0	; bool: enable SSE
	sse_connections			dq	0	; list of active SSE connections
	sse_event_handlers		dq	0	; map of event handlers
	sse_broadcast_enabled		dq	1	; allow broadcasting
	sse_retry_timeout		dq	1000	; milliseconds
	sse_max_connections		dq	1000
	sse_connection_count		dq	0
}

	; Initialize SSE
falign
sse$init:
	prolog	sse$init
	cmp	qword [sse_enabled], 0
	je	.skip
	call	list$new
	mov	[sse_connections], rax
	call	unsignedmap$new
	mov	[sse_event_handlers], rax
.skip:
	epilog

	; Check if request is SSE upgrade
	; rdi == request headers map
	; Returns: 1 if SSE, 0 if not
falign
sse$is_sse_request:
	prolog	sse$is_sse_request
	; check for Accept: text/event-stream header
	mov	rsi, .accept_header
	call	unsignedmap$at
	test	rax, rax
	jz	.not_sse
	mov	rsi, .event_stream_type
	; compare values
	mov	rax, 1
	epilog
.not_sse:
	xor	eax, eax
	epilog
cleartext .accept_header, 'Accept'
cleartext .event_stream_type, 'text/event-stream'

	; Upgrade connection to SSE
	; rdi == client connection/socket
	; Returns: success (1/0) in rax
falign
sse$upgrade:
	prolog	sse$upgrade
	cmp	qword [sse_connection_count], [sse_max_connections]
	jge	.too_many_connections
	push	rbx
	mov	rbx, rdi	; connection
	; add to active connections list
	mov	rdi, [sse_connections]
	mov	rsi, rbx
	call	list$push_back
	inc	qword [sse_connection_count]
	; send SSE headers
	call	sse$send_headers
	mov	rax, 1
	pop	rbx
	epilog
.too_many_connections:
	xor	eax, eax
	epilog

	; Send SSE headers to client
	; rdi == connection
falign
sse$send_headers:
	prolog	sse$send_headers
	push	rbx
	mov	rbx, rdi
	; send: HTTP/1.1 200 OK
	mov	rsi, .http_ok
	; send: Content-Type: text/event-stream
	mov	rsi, .content_type_header
	; send: Cache-Control: no-cache
	mov	rsi, .cache_control
	; send: Connection: keep-alive
	mov	rsi, .connection_keepalive
	; send blank line to signal end of headers
	mov	rsi, .blank_line
	pop	rbx
	epilog
cleartext .http_ok, 'HTTP/1.1 200 OK'
cleartext .content_type_header, 'Content-Type: text/event-stream'
cleartext .cache_control, 'Cache-Control: no-cache'
cleartext .connection_keepalive, 'Connection: keep-alive'
cleartext .blank_line, ''

	; Send event to specific connection
	; rdi == connection, rsi == event data
falign
sse$send_event:
	prolog	sse$send_event
	push	rbx r12
	mov	rbx, rdi	; connection
	mov	r12, rsi	; event data
	call	buffer$new
	mov	r13, rax
	; format: "data: {event_data}\n\n"
	mov	rdi, r13
	mov	rsi, .data_prefix
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .double_newline
	call	buffer$append_string
	; send to connection
	mov	rdi, rbx
	mov	rsi, [r13+buffer_itself_ofs]
	mov	rdx, [r13+buffer_length_ofs]
	call	buffer$destroy
	mov	rdi, r13
	call	buffer$destroy
	pop	r12 rbx
	epilog
cleartext .data_prefix, 'data: '
cleartext .double_newline, ''

	; Send event with custom ID
	; rdi == connection, rsi == event ID, rdx == event data
falign
sse$send_event_with_id:
	prolog	sse$send_event_with_id
	push	rbx r12 r13
	mov	rbx, rdi	; connection
	mov	r12, rsi	; event ID
	mov	r13, rdx	; event data
	call	buffer$new
	mov	r8, rax
	; format: "id: {id}\ndata: {data}\n\n"
	mov	rdi, r8
	mov	rsi, .id_prefix
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .newline
	call	buffer$append_string
	mov	rsi, .data_prefix
	call	buffer$append_string
	mov	rsi, r13
	call	buffer$append_string
	mov	rsi, .double_newline
	call	buffer$append_string
	; send to connection
	mov	rdi, rbx
	mov	rsi, [r8+buffer_itself_ofs]
	mov	rdx, [r8+buffer_length_ofs]
	mov	rdi, r8
	call	buffer$destroy
	pop	r13 r12 rbx
	epilog
cleartext .id_prefix, 'id: '
cleartext .newline, ''

	; Send named event
	; rdi == connection, rsi == event name, rdx == event data
falign
sse$send_named_event:
	prolog	sse$send_named_event
	push	rbx r12 r13
	mov	rbx, rdi	; connection
	mov	r12, rsi	; event name
	mov	r13, rdx	; event data
	call	buffer$new
	mov	r8, rax
	; format: "event: {name}\ndata: {data}\n\n"
	mov	rdi, r8
	mov	rsi, .event_prefix
	call	buffer$append_string
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .newline
	call	buffer$append_string
	mov	rsi, .data_prefix
	call	buffer$append_string
	mov	rsi, r13
	call	buffer$append_string
	mov	rsi, .double_newline
	call	buffer$append_string
	; send to connection
	mov	rdi, rbx
	mov	rsi, [r8+buffer_itself_ofs]
	mov	rdx, [r8+buffer_length_ofs]
	mov	rdi, r8
	call	buffer$destroy
	pop	r13 r12 rbx
	epilog
cleartext .event_prefix, 'event: '

	; Broadcast event to all connected clients
	; rdi == event data
falign
sse$broadcast:
	prolog	sse$broadcast
	cmp	qword [sse_broadcast_enabled], 0
	je	.skip
	push	rbx r12
	mov	rbx, rdi	; event data
	; iterate through all connections
	mov	rdi, [sse_connections]
	xor	rcx, rcx
.broadcast_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.broadcast_done
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.broadcast_next
	mov	rdi, rax	; connection
	mov	rsi, rbx	; event data
	call	sse$send_event
.broadcast_next:
	inc	rcx
	jmp	.broadcast_loop
.broadcast_done:
	pop	r12 rbx
.skip:
	epilog

	; Broadcast named event to all clients
	; rdi == event name, rsi == event data
falign
sse$broadcast_named:
	prolog	sse$broadcast_named
	push	rbx r12
	mov	rbx, rdi	; event name
	mov	r12, rsi	; event data
	mov	rdi, [sse_connections]
	xor	rcx, rcx
.broadcast_named_loop:
	cmp	rcx, [rdi+list_count_ofs]
	jge	.broadcast_named_done
	mov	rsi, rcx
	call	list$at
	test	rax, rax
	jz	.broadcast_named_next
	mov	rdi, rax	; connection
	mov	rsi, rbx	; event name
	mov	rdx, r12	; event data
	call	sse$send_named_event
.broadcast_named_next:
	inc	rcx
	jmp	.broadcast_named_loop
.broadcast_named_done:
	pop	r12 rbx
	epilog

	; Register event handler
	; rdi == event name, rsi == handler function pointer
falign
sse$register_handler:
	prolog	sse$register_handler
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [sse_event_handlers]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Close SSE connection
	; rdi == connection
falign
sse$close_connection:
	prolog	sse$close_connection
	mov	rbx, rdi
	; remove from active connections
	mov	rdi, [sse_connections]
	mov	rsi, rbx
	call	list$remove
	dec	qword [sse_connection_count]
	epilog

	; Get active SSE connection count
	; Returns: count in rax
falign
sse$get_connection_count:
	prolog	sse$get_connection_count
	mov	rax, [sse_connection_count]
	epilog

	; Send heartbeat/ping
	; rdi == connection
falign
sse$send_ping:
	prolog	sse$send_ping
	mov	rbx, rdi
	mov	rsi, .ping_comment
	call	buffer$new
	mov	r12, rax
	mov	rdi, r12
	call	buffer$append_string
	mov	rsi, [r12+buffer_itself_ofs]
	mov	rdx, [r12+buffer_length_ofs]
	mov	rdi, rbx
	; send ping/comment
	mov	rdi, r12
	call	buffer$destroy
	epilog
cleartext .ping_comment, ': ping'
