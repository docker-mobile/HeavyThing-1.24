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
	; template.inc: Template engine (Mustache/Handlebars-like syntax)
	;

globals
{
	template_enabled		dq	0	; bool: enable templating
	template_cache			dq	0	; map of compiled templates
	template_partials_dir		dq	.default_partials
	template_data_stack		dq	0	; stack of template contexts
	template_delimiters_left	dq	.default_left_delim
	template_delimiters_right	dq	.default_right_delim
	template_auto_escape		dq	1	; auto HTML escape
	template_strict_mode		dq	0	; error on missing vars
}

	; Initialize template engine
falign
template$init:
	prolog	template$init
	cmp	qword [template_enabled], 0
	je	.skip
	call	unsignedmap$new
	mov	[template_cache], rax
	call	list$new
	mov	[template_data_stack], rax
.skip:
	epilog

	; Load and compile template from file
	; rdi == template path
	; Returns: compiled template in rax
falign
template$load:
	prolog	template$load
	push	rbx
	mov	rbx, rdi	; path
	; check cache
	mov	rdi, [template_cache]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jnz	.cached
	; load from file
	mov	rdi, rbx
	call	file$read_all
	mov	r12, rax	; file contents
	; compile template
	call	template$compile
	mov	r13, rax	; compiled template
	; cache it
	mov	rdi, [template_cache]
	mov	rsi, rbx
	mov	rdx, r13
	call	unsignedmap$insert
	mov	rax, r13
	pop	rbx
	epilog
.cached:
	pop	rbx
	epilog

	; Compile raw template string
	; rdi == template string
	; Returns: compiled template in rax
falign
template$compile:
	prolog	template$compile
	push	rbx
	mov	rbx, rdi	; template string
	call	buffer$new
	mov	r12, rax	; output buffer
	; parse template for variables: {{variable}}
	mov	rdi, rbx
	mov	rsi, [template_delimiters_left]
	; scan for delimiters
.parse_loop:
	; placeholder: would parse and tokenize template
	; for now, return raw template
	mov	rax, rbx
	pop	rbx
	epilog

	; Render template with data
	; rdi == compiled template, rsi == data context (map)
	; Returns: rendered output in rax
falign
template$render:
	prolog	template$render
	push	rbx r12 r13
	mov	rbx, rdi	; template
	mov	r12, rsi	; data
	; push context onto stack
	mov	rdi, [template_data_stack]
	mov	rsi, r12
	call	list$push_back
	call	buffer$new
	mov	r13, rax	; output buffer
	; process template
	call	template$process_template
	mov	rsi, [r13+buffer_itself_ofs]
	mov	rdx, [r13+buffer_length_ofs]
	call	string$from_utf8
	mov	r8, rax	; output string
	mov	rdi, r13
	call	buffer$destroy
	; pop context
	mov	rdi, [template_data_stack]
	call	list$pop_back
	mov	rax, r8
	pop	r13 r12 rbx
	epilog

	; Process template and expand variables
falign
template$process_template:
	prolog	template$process_template
	; placeholder: would iterate through template and expand {{var}} syntax
	epilog

	; Get variable from current context
	; rdi == variable name
	; Returns: value in rax
falign
template$get_var:
	prolog	template$get_var
	push	rbx
	mov	rbx, rdi	; var name
	; get current context from stack
	mov	rdi, [template_data_stack]
	mov	rsi, 1	; peek without removing
	call	list$peek_back
	test	rax, rax
	jz	.var_not_found
	; look up variable in context
	mov	rdi, rax	; context map
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.var_not_found
	; auto-escape if enabled
	cmp	qword [template_auto_escape], 0
	je	.no_escape
	mov	rdi, rax
	call	template$html_escape
.no_escape:
	pop	rbx
	epilog
.var_not_found:
	cmp	qword [template_strict_mode], 0
	je	.lenient_mode
	; raise error
	mov	rsi, .var_not_found_msg
	call	string$from_utf8
	mov	rax, rsi
	pop	rbx
	epilog
.lenient_mode:
	mov	rsi, .empty_string
	call	string$from_utf8
	mov	rax, rsi
	pop	rbx
	epilog
cleartext .var_not_found_msg, '[undefined]'
cleartext .empty_string, ''

	; HTML escape string
	; rdi == input string
	; Returns: escaped string in rax
falign
template$html_escape:
	prolog	template$html_escape
	call	buffer$new
	mov	rbx, rax
	mov	r12, rdi
	; iterate through input and escape special chars
	xor	rcx, rcx
.escape_loop:
	cmp	rcx, [rdi+string_length_ofs]
	jge	.escape_done
	mov	al, [rdi+rcx+string_data_ofs]
	cmp	al, '<'
	je	.escape_lt
	cmp	al, '>'
	je	.escape_gt
	cmp	al, '&'
	je	.escape_amp
	cmp	al, '"'
	je	.escape_quot
	mov	rdi, rbx
	mov	rsi, rax
	call	buffer$append_char
	inc	rcx
	jmp	.escape_loop
.escape_lt:
	mov	rdi, rbx
	mov	rsi, .lt_entity
	call	buffer$append_string
	inc	rcx
	jmp	.escape_loop
.escape_gt:
	mov	rdi, rbx
	mov	rsi, .gt_entity
	call	buffer$append_string
	inc	rcx
	jmp	.escape_loop
.escape_amp:
	mov	rdi, rbx
	mov	rsi, .amp_entity
	call	buffer$append_string
	inc	rcx
	jmp	.escape_loop
.escape_quot:
	mov	rdi, rbx
	mov	rsi, .quot_entity
	call	buffer$append_string
	inc	rcx
	jmp	.escape_loop
.escape_done:
	mov	rsi, [rbx+buffer_itself_ofs]
	mov	rdx, [rbx+buffer_length_ofs]
	call	string$from_utf8
	mov	r8, rax
	mov	rdi, rbx
	call	buffer$destroy
	mov	rax, r8
	epilog
cleartext .lt_entity, '&lt;'
cleartext .gt_entity, '&gt;'
cleartext .amp_entity, '&amp;'
cleartext .quot_entity, '&quot;'

	; Register partial template
	; rdi == partial name, rsi == template path
falign
template$register_partial:
	prolog	template$register_partial
	push	rbx r12
	mov	rbx, rdi	; name
	mov	r12, rsi	; path
	mov	rdi, r12
	call	template$load
	; add to template cache with partial: prefix
	pop	r12 rbx
	epilog

	; Include partial in template
	; rdi == partial name, rsi == data context
	; Returns: rendered partial in rax
falign
template$include_partial:
	prolog	template$include_partial
	push	rbx r12
	mov	rbx, rdi	; partial name
	mov	r12, rsi	; data
	; look up partial
	mov	rdi, [template_cache]
	mov	rsi, rbx
	call	unsignedmap$at
	test	rax, rax
	jz	.partial_not_found
	mov	rdi, rax	; template
	mov	rsi, r12	; data
	call	template$render
	pop	r12 rbx
	epilog
.partial_not_found:
	mov	rsi, .empty_string
	call	string$from_utf8
	pop	r12 rbx
	epilog
cleartext .empty_string, ''

	; Conditional block ({{#if variable}}...{{/if}})
	; rdi == variable value
	; Returns: 1 if truthy, 0 if falsy
falign
template$is_truthy:
	prolog	template$is_truthy
	cmp	rdi, 0
	je	.falsy
	cmp	rdi, .false_str
	je	.falsy
	cmp	rdi, .zero_str
	je	.falsy
	mov	rax, 1
	epilog
.falsy:
	xor	eax, eax
	epilog
cleartext .false_str, 'false'
cleartext .zero_str, '0'

	; Loop through array ({{#each array}}...{{/each}})
	; rdi == array/list, rsi == template body
	; Returns: rendered output in rax
falign
template$loop_array:
	prolog	template$loop_array
	call	buffer$new
	mov	rbx, rax	; output
	; iterate through array
	epilog

	; Clear template cache
falign
template$clear_cache:
	prolog	template$clear_cache
	mov	rdi, [template_cache]
	call	unsignedmap$clear
	epilog

cleartext .default_left_delim, '{{'
cleartext .default_right_delim, '}}'
cleartext .default_partials, '/etc/rwasa/partials'
