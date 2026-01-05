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
	; websocket_support.inc: WebSocket protocol support framework
	;

globals
{
	websocket_enabled	dq	0	; bool: enable WebSocket
	websocket_connections	dq	0	; list of active WS connections
	websocket_handlers	dq	0	; map of endpoint handlers
	max_ws_connections	dq	1000	; max WebSocket connections
	ws_read_timeout		dq	30000	; read timeout in ms
	ws_write_timeout	dq	5000	; write timeout in ms
}

	; Initialize WebSocket system
falign
websocket_support$init:
	prolog	websocket_support$init
	cmp	qword [websocket_enabled], 0
	je	.skip
	call	list$new
	mov	[websocket_connections], rax
	call	unsignedmap$new
	mov	[websocket_handlers], rax
.skip:
	epilog

	; Check if request is WebSocket upgrade
	; rdi == mimelike request object
	; Returns: 1 if WS upgrade, 0 otherwise
falign
websocket_support$is_upgrade_request:
	prolog	websocket_support$is_upgrade_request
	push	rdi
	; check Upgrade header
	mov	rdi, rdi		; request object
	; get Upgrade header value
	; for now, stub - return 0
	xor	eax, eax
	pop	rdi
	epilog

	; Handle WebSocket handshake
	; rdi == request object, rsi == socket fd
	; Returns: 1 if success, 0 otherwise
falign
websocket_support$handshake:
	prolog	websocket_support$handshake
	push	rdi rsi
	; verify WebSocket headers
	; generate Sec-WebSocket-Accept
	; send 101 Switching Protocols response
	; for now, stub
	pop	rsi rdi
	mov	rax, 1
	epilog

	; Register WebSocket endpoint handler
	; rdi == endpoint path (e.g., "/ws")
	; rsi == handler function pointer
falign
websocket_support$register_handler:
	prolog	websocket_support$register_handler
	mov	rbx, rdi
	mov	r12, rsi
	mov	rdi, [websocket_handlers]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Read WebSocket frame
	; rdi == socket fd
	; Returns: frame data in rax buffer
falign
websocket_support$read_frame:
	prolog	websocket_support$read_frame
	push	rdi
	; read frame header (2 bytes)
	; determine payload length
	; read payload
	; unmask payload if needed
	; for now, stub
	pop	rdi
	call	buffer$new
	epilog

	; Write WebSocket frame
	; rdi == socket fd, rsi == message data
	; Returns: bytes written in rax
falign
websocket_support$write_frame:
	prolog	websocket_support$write_frame
	push	rdi rsi
	; build frame header
	; determine payload length
	; apply masking if client
	; write to socket
	pop	rsi rdi
	mov	rax, 1	; stub - return 1 byte written
	epilog

	; Broadcast message to all WS connections
	; rdi == message string
falign
websocket_support$broadcast:
	prolog	websocket_support$broadcast
	push	rdi
	; iterate through websocket_connections
	; write frame to each
	pop	rdi
	epilog

	; Close WebSocket connection
	; rdi == socket fd
falign
websocket_support$close:
	prolog	websocket_support$close
	push	rdi
	; send close frame
	; close socket
	pop	rdi
	mov	eax, syscall_close
	mov	edi, edi
	syscall
	epilog

	; Get active WebSocket connection count
	; Returns: count in rax
falign
websocket_support$get_connection_count:
	prolog	websocket_support$get_connection_count
	mov	rdi, [websocket_connections]
	call	list$count
	epilog

	; Handle WebSocket message
	; rdi == connection id, rsi == message data
falign
websocket_support$handle_message:
	prolog	websocket_support$handle_message
	push	rbx r12
	mov	rbx, rdi	; connection id
	mov	r12, rsi	; message
	; get handler for this endpoint
	; call handler with message
	; for now, stub
	pop	r12 rbx
	epilog
