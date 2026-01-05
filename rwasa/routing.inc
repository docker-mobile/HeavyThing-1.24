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
	; routing.inc: Advanced request routing and dispatching
	;

globals
{
	routing_enabled		dq	0	; bool: enable routing
	route_table		dq	0	; map of routes
	default_handler		dq	0	; default 404 handler
	route_cache		dq	0	; cache for frequently accessed routes
}

	; Initialize routing system
falign
routing$init:
	prolog	routing$init
	cmp	qword [routing_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[route_table], rax
	call	unsignedmap$new
	mov	[route_cache], rax
.skip:
	epilog

	; Register route handler
	; rdi == route pattern (e.g., "/api/users")
	; rsi == handler function pointer
falign
routing$register:
	prolog	routing$register
	mov	rbx, rdi	; route pattern
	mov	r12, rsi	; handler
	mov	rdi, [route_table]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	epilog

	; Match route and get handler
	; rdi == request path
	; Returns: handler function pointer in rax, or 0 if not found
falign
routing$match:
	prolog	routing$match
	push	rbx
	mov	rbx, rdi	; path
	; check cache first
	mov	rdi, [route_cache]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.cache_hit
	; check route table
	mov	rdi, [route_table]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.not_found
	; cache the result
	mov	r12, rax
	mov	rdi, [route_cache]
	mov	rsi, rbx
	mov	rdx, r12
	call	unsignedmap$insert
	mov	rax, r12
	jmp	.match_done
.cache_hit:
.match_done:
	pop	rbx
	epilog
.not_found:
	mov	rax, [default_handler]
	jmp	.match_done

	; Match route with parameters (e.g., /api/users/{id})
	; rdi == request path, rsi == route pattern
	; Returns: 1 if matches, 0 otherwise
falign
routing$match_with_params:
	prolog	routing$match_with_params
	push	rbx r12 r13
	mov	rbx, rdi	; path
	mov	r12, rsi	; pattern
	mov	rdi, rbx
	mov	rsi, r12
	call	string$equals
	test	eax, eax
	jnz	.params_match
	; check for wildcard patterns
	mov	rdi, r12
	mov	rsi, .param_marker
	call	string$contains
	test	eax, eax
	jz	.no_params_match
	; do pattern matching with wildcards
	xor	eax, eax	; stub - return no match for now
	jmp	.params_done
.params_match:
	mov	rax, 1
	jmp	.params_done
.no_params_match:
	xor	eax, eax
.params_done:
	pop	r13 r12 rbx
	epilog
cleartext .param_marker, '{'

	; Set default 404 handler
	; rdi == handler function pointer
falign
routing$set_default_handler:
	prolog	routing$set_default_handler
	mov	[default_handler], rdi
	epilog

	; Clear route cache
falign
routing$clear_cache:
	prolog	routing$clear_cache
	mov	rdi, [route_cache]
	call	unsignedmap$clear
	epilog

	; Get route count
	; Returns: number of registered routes in rax
falign
routing$get_count:
	prolog	routing$get_count
	mov	rdi, [route_table]
	call	unsignedmap$at
	epilog

	; HTTP method-based routing
	; rdi == request path, rsi == HTTP method (GET, POST, etc)
	; Returns: handler in rax
falign
routing$match_with_method:
	prolog	routing$match_with_method
	push	rbx r12
	mov	rbx, rdi	; path
	mov	r12, rsi	; method
	; combine path and method into single key
	call	buffer$new
	mov	r13, rax
	mov	rdi, rax
	mov	rsi, r12
	call	buffer$append_string
	mov	rsi, .method_sep
	call	buffer$append_string
	mov	rsi, rbx
	call	buffer$append_string
	mov	rsi, [r13+buffer_itself_ofs]
	mov	rdx, [r13+buffer_length_ofs]
	call	string$from_utf8
	mov	r12, rax
	mov	rdi, [route_table]
	mov	rsi, r12
	call	unsignedmap$at
	mov	rbx, rax
	mov	rdi, r13
	call	buffer$destroy
	mov	rax, rbx
	pop	r12 rbx
	epilog
cleartext .method_sep, ':'
