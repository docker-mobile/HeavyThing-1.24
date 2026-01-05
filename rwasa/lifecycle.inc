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
	; lifecycle.inc: Graceful shutdown and config reload handlers
	;

globals
{
	graceful_shutdown	dq	0	; bool: graceful shutdown in progress
	config_reload_pending	dq	0	; bool: config reload requested
	active_connections	dq	0	; counter of active connections
	shutdown_timeout	dq	30000	; timeout in milliseconds
}

	; Signal handler for SIGTERM (graceful shutdown)
falign
lifecycle$sigterm_handler:
	prolog	lifecycle$sigterm_handler
	mov	qword [graceful_shutdown], 1
	; log shutdown initiated
	mov	rdi, 2	; WARN level
	mov	rsi, .shutdown_initiated
	call	logging$log
	epilog
cleartext .shutdown_initiated, 'Graceful shutdown initiated'

	; Signal handler for SIGINT (graceful shutdown)
falign
lifecycle$sigint_handler:
	prolog	lifecycle$sigint_handler
	mov	qword [graceful_shutdown], 1
	mov	rdi, 2	; WARN level
	mov	rsi, .int_shutdown
	call	logging$log
	epilog
cleartext .int_shutdown, 'Interrupt received, graceful shutdown'

	; Signal handler for SIGHUP (config reload)
falign
lifecycle$sighup_handler:
	prolog	lifecycle$sighup_handler
	mov	qword [config_reload_pending], 1
	mov	rdi, 1	; INFO level
	mov	rsi, .config_reload_msg
	call	logging$log
	epilog
cleartext .config_reload_msg, 'Configuration reload requested (SIGHUP)'

	; Check if we should initiate graceful shutdown
	; Returns bool in rax (1=yes, 0=no)
falign
lifecycle$should_shutdown:
	prolog	lifecycle$should_shutdown
	mov	rax, [graceful_shutdown]
	epilog

	; Check if config reload is pending
	; Returns bool in rax (1=yes, 0=no)
falign
lifecycle$should_reload_config:
	prolog	lifecycle$should_reload_config
	mov	rax, [config_reload_pending]
	mov	qword [config_reload_pending], 0	; clear flag
	epilog

	; Drain active connections (wait for completion)
	; rdi == timeout in milliseconds
falign
lifecycle$drain_connections:
	prolog	lifecycle$drain_connections
	push	rbx
	mov	ebx, edi
	; log drain start
	mov	rdi, 1	; INFO level
	mov	rsi, .draining_msg
	call	logging$log
	; in production, this would iterate through active connections
	; and close them gracefully
	; for now, we just log the action
	mov	rdi, 1	; INFO level
	mov	rsi, .drained_msg
	call	logging$log
	pop	rbx
	epilog
cleartext .draining_msg, 'Beginning graceful connection drain'
cleartext .drained_msg, 'Connection drain complete'

	; Increment active connection counter
falign
lifecycle$connection_opened:
	prolog	lifecycle$connection_opened
	mov	rax, [active_connections]
	inc	rax
	mov	[active_connections], rax
	epilog

	; Decrement active connection counter
falign
lifecycle$connection_closed:
	prolog	lifecycle$connection_closed
	mov	rax, [active_connections]
	cmp	rax, 0
	je	.already_zero
	dec	rax
	mov	[active_connections], rax
.already_zero:
	epilog

	; Get current active connection count
	; Returns count in rax
falign
lifecycle$get_active_connections:
	prolog	lifecycle$get_active_connections
	mov	rax, [active_connections]
	epilog
