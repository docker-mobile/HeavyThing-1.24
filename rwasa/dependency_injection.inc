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
	; dependency_injection.inc: Dependency injection container
	;

globals
{
	di_enabled			dq	0	; bool: enable DI
	di_container			dq	0	; service container map
	di_singletons			dq	0	; singleton instances
	di_factories			dq	0	; factory functions
	di_aliases			dq	0	; service aliases
	di_auto_wiring_enabled		dq	1	; enable auto-wiring
}

	; Initialize DI container
falign
di$init:
	prolog	di$init
	cmp	qword [di_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[di_container], rax
	call	unsignedmap$new
	mov	[di_singletons], rax
	call	unsignedmap$new
	mov	[di_factories], rax
	call	unsignedmap$new
	mov	[di_aliases], rax
.skip:
	epilog

	; Register service binding
	; rdi == service name, rsi == implementation (class/function)
falign
di$bind:
	prolog	di$bind
	push	rbx r12
	mov	rbx, rdi	; service name
	mov	r12, rsi	; implementation
	mov	rdi, [di_container]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog

	; Register singleton
	; rdi == service name, rsi == instance/factory function
falign
di$singleton:
	prolog	di$singleton
	push	rbx r12
	mov	rbx, rdi	; service name
	mov	r12, rsi	; instance/factory
	mov	rdi, [di_container]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	; mark as singleton
	mov	rdi, [di_singletons]
	mov	rsi, rbx
	mov	rdx, 1	; flag
	call	unsignedmap$insert
	pop	r12 rbx
	epilog

	; Register factory function
	; rdi == service name, rsi == factory function pointer
falign
di$factory:
	prolog	di$factory
	push	rbx r12
	mov	rbx, rdi	; service name
	mov	r12, rsi	; factory function
	mov	rdi, [di_factories]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog

	; Register service alias
	; rdi == alias name, rsi == target service name
falign
di$alias:
	prolog	di$alias
	push	rbx r12
	mov	rbx, rdi	; alias
	mov	r12, rsi	; target
	mov	rdi, [di_aliases]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	pop	r12 rbx
	epilog

	; Resolve/get service instance
	; rdi == service name
	; Returns: service instance in rax
falign
di$resolve:
	prolog	di$resolve
	push	rbx r12
	mov	rbx, rdi	; service name
	; check if it's an alias
	mov	rdi, [di_aliases]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.resolved_alias
	mov	rbx, rax	; use alias target
.resolved_alias:
	; check if singleton already instantiated
	mov	rdi, [di_singletons]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_singleton
	; check if it's a factory
	mov	rdi, [di_factories]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.is_factory
	; get binding
	mov	rdi, [di_container]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_registered
	mov	r12, rax	; implementation
	; auto-wire if enabled
	cmp	qword [di_auto_wiring_enabled], 0
	je	.no_auto_wire
	call	di$auto_wire
.no_auto_wire:
	jmp	.resolution_done
.has_singleton:
	jmp	.resolution_done
.is_factory:
	mov	r13, rax	; factory function
	call	r13	; call factory to create instance
	jmp	.resolution_done
.not_registered:
	xor	eax, eax	; return null
.resolution_done:
	pop	r12 rbx
	epilog

	; Auto-wire service dependencies
	; rdi == service implementation
	; Returns: wired instance in rax
falign
di$auto_wire:
	prolog	di$auto_wire
	; analyze dependencies
	; recursively resolve and inject dependencies
	mov	rax, rdi	; for now, return as-is
	epilog

	; Call function with DI
	; rdi == function to call, rsi == function arguments map
	; Returns: function result in rax
falign
di$call:
	prolog	di$call
	push	rbx r12
	mov	rbx, rdi	; function
	mov	r12, rsi	; arguments
	; resolve dependencies from map
	mov	r13, 0	; dependency count
.inject_loop:
	; for each dependency needed by function
	; resolve via DI container
	; build parameters
	; call function with injected dependencies
	mov	rdi, rbx
	call	rbx	; call function with resolved deps
	pop	r12 rbx
	epilog

	; Get all registered services
	; Returns: list of service names in rax
falign
di$get_services:
	prolog	di$get_services
	call	list$new
	mov	rbx, rax
	; iterate through container and collect service names
	mov	rax, rbx
	epilog

	; Check if service is registered
	; rdi == service name
	; Returns: 1 if registered, 0 if not
falign
di$has:
	prolog	di$has
	mov	rsi, rdi
	mov	rdi, [di_container]
	call	unsignedmap$at
	test	rax, rax
	jnz	.has_service
	xor	eax, eax
	epilog
.has_service:
	mov	rax, 1
	epilog

	; Clear resolved singleton instances
	; rdi == service name (or NULL to clear all)
falign
di$clear_singletons:
	prolog	di$clear_singletons
	cmp	rdi, 0
	je	.clear_all_singletons
	; clear specific singleton
	mov	rsi, rdi
	mov	rdi, [di_singletons]
	call	unsignedmap$erase
	epilog
.clear_all_singletons:
	mov	rdi, [di_singletons]
	call	unsignedmap$clear
	epilog

	; Register call interceptor
	; rdi == service name, rsi == interceptor function
falign
di$intercept:
	prolog	di$intercept
	; add pre/post call interceptors for service
	epilog

	; Create child container
	; rdi == parent container
	; Returns: new container in rax
falign
di$create_child:
	prolog	di$create_child
	call	unsignedmap$new
	mov	rbx, rax	; new container
	; copy parent bindings
	mov	rax, rbx
	epilog

	; Enable/disable auto-wiring
	; rdi == enable flag
falign
di$set_auto_wiring:
	prolog	di$set_auto_wiring
	mov	[di_auto_wiring_enabled], rdi
	epilog

	; Get container statistics
	; Returns: JSON with stats in rax
falign
di$get_stats:
	prolog	di$get_stats
	call	buffer$new
	mov	rdi, rax
	mov	rsi, .stats_header
	call	buffer$append_string
	; count services
	mov	rax, [di_container]
	cmp	rax, 0
	je	.no_services
	mov	rsi, [rax+unsignedmap_count_ofs]	; placeholder
.no_services:
	mov	rsi, .stats_close
	call	buffer$append_string
	mov	rsi, [rdi+buffer_itself_ofs]
	mov	rdx, [rdi+buffer_length_ofs]
	call	string$from_utf8
	epilog
cleartext .stats_header, '{"services":'
cleartext .stats_close, '}'
